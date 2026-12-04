#include "WindowsBluetoothConnector.h"
#include "Headphones.h"
#include <algorithm>
#include <chrono>
#include <cctype>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <functiondiscoverykeys_devpkey.h>
#include <wrl/client.h>
#include <cwctype>
#include <cmath>
using Clock = std::chrono::steady_clock;
static long long ms(Clock::time_point t){return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-t).count();}
static std::string upper(std::string s){for(auto& c:s)c=static_cast<char>(std::toupper(static_cast<unsigned char>(c)));return s;}
static std::string q(const std::string& s){std::string r="\"";const char* hex="0123456789abcdef";for(unsigned char c:s){if(c=='"'||c=='\\'){r+='\\';r+=char(c);}else if(c<32){r+="\\u00";r+=hex[c>>4];r+=hex[c&15];}else r+=char(c);}return r+'"';}
static const char* b(bool x){return x?"true":"false";}
static void require(bool x,const char* m){if(!x)throw std::runtime_error(m);}
static int number(const std::string& s,int lo,int hi){size_t n=0;int v=std::stoi(s,&n);require(n==s.size()&&v>=lo&&v<=hi,"Invalid value");return v;}
static bool flag(const std::string& s){require(s=="on"||s=="off","Expected on or off");return s=="on";}
static bool addr(const std::string& s){if(s.size()!=17)return false;for(size_t i=0;i<s.size();i++)if(i%3==2?s[i]!=':':!std::isxdigit(static_cast<unsigned char>(s[i])))return false;return true;}
static void arity(const std::vector<std::string>& a,size_t n){require(a.size()==n,"Invalid command arguments");}
static std::string devices(Headphones& h){std::string r="[";bool first=true;for(const auto& d:h.getPairedDevices()){if(!first)r+=",";first=false;r+="{\"address\":"+q(d.address)+",\"name\":"+q(d.name)+",\"slot\":"+std::to_string(d.slot)+",\"playback\":"+b(d.playback)+",\"classOfDevice\":"+std::to_string(d.classOfDevice)+"}";}return r+"]";}
static const char* result_name(int n){switch(n){case 0:return "success";case 1:return "refused";case 2:return "call active";case 3:return "destination A2DP unavailable";case 4:return "voice assistant active";case -1:return "no confirmation";default:return "unknown result";}}
static void refresh(Headphones& h,bool pin=false){std::string error;for(int i=0;i<2;i++){try{if(pin)h.requestPlaybackPin();else h.requestPlaybackDevices();return;}catch(const std::exception& e){error=e.what();if(i==0)std::this_thread::sleep_for(std::chrono::milliseconds(150));}}throw std::runtime_error(error);}
struct Session {
 BluetoothWrapper link{std::make_unique<WindowsBluetoothConnector>()};
 std::unique_ptr<Headphones> h;
 void release(){h.reset();link.disconnect();}
 Headphones& active(){require(h&&link.isConnected(),"Control link not open");return *h;}
 Buffer get(unsigned char cmd,unsigned char sub,unsigned char ret){return link.sendCommandAndReadResponse({(char)cmd,(char)sub},ret,sub);}
 std::string snapshot(){auto& x=active();refresh(x);return "{\"devices\":"+devices(x)+"}";}
 // Strict XM5 V2 reads. Do not infer support from a cached value or ACK.
 std::string anc(){auto r=get(0x66,0x17,0x67);require(r.size()>=7&&r[2]==1&&((unsigned char)r[3])<=1&&((unsigned char)r[4])<=1&&((unsigned char)r[5])<=1&&((unsigned char)r[6])<=20,"Unexpected noise-control response");bool on=r[3]!=0, ambient=r[4]!=0;return "{\"mode\":"+q(!on?"off":ambient?"ambient":"nc")+",\"level\":"+std::to_string((unsigned char)r[6])+",\"voice\":"+b(r[5]!=0)+"}";}
 std::string eq(){auto r=get(V2Command::EQ_GET,0,V2Command::EQ_RET);require(r.size()>=10&&r[3]==6,"Unexpected XM5 equalizer layout");std::string s="{\"preset\":"+std::to_string((unsigned char)r[2])+",\"bands\":[";for(int i=4;i<10;i++){require((unsigned char)r[i]<=20,"Invalid EQ band");if(i>4)s+=",";s+=std::to_string((int)(unsigned char)r[i]-10);}return s+"]}";}
 std::string dsee(){auto r=get(V2Command::DSEE_GET,1,V2Command::DSEE_RET);require(r.size()>=3&&(unsigned char)r[2]<=1,"Unexpected DSEE response");return b(r[2]!=0);}
 std::string speak(){auto r=get(V2Command::BTNMODE_GET,V2Command::SUB_SPEAK_TO_CHAT,V2Command::BTNMODE_RET);require(r.size()>=3&&(unsigned char)r[2]<=1,"Unexpected Speak-to-Chat response");return b(r[2]==0);}
 std::string battery(){auto r=get(V2Command::BATTERY_GET,V2Command::BATTERY_SUB_SINGLE,V2Command::BATTERY_RET);require(r.size()>=4&&(unsigned char)r[2]<=100,"Unexpected battery response");return "{\"percent\":"+std::to_string((unsigned char)r[2])+",\"charging\":"+b(r[3]==1)+"}";}
 std::string run(const std::vector<std::string>& a){
  require(!a.empty(),"Empty command");const auto& c=a[0];
  if(c=="release"){arity(a,1);release();return "null";}
  if(c=="discover"){arity(a,1);std::string r="[";bool first=true;for(const auto& d:link.getConnectedDevices()){if(upper(d.name).find("WH-1000XM5")==std::string::npos)continue;if(!first)r+=",";first=false;r+="{\"address\":"+q(d.mac)+",\"name\":"+q(d.name)+"}";}return r+"]";}
  if(c=="open"){arity(a,2);require(addr(a[1]),"Invalid Bluetooth address");release();auto ds=link.getConnectedDevices();auto it=std::find_if(ds.begin(),ds.end(),[&](const auto& d){return upper(d.mac)==upper(a[1])&&upper(d.name).find("WH-1000XM5")!=std::string::npos;});require(it!=ds.end(),"Connect your WH-1000XM5 to Windows first");try{link.connect(it->mac);require(link.getProtocolVersion()==SonyProtocolVersion::V2,"Only XM5 V2 is supported");auto next=std::make_unique<Headphones>(link);next->setDeviceName(it->name);next->initDevice();next->requestMultipoint();h=std::move(next);return "{\"devices\":"+(h->hasPairedDevices()?devices(*h):"null")+",\"pin\":"+(h->hasPlaybackPinState()?b(h->isPlaybackPinned()):"null")+",\"multipoint\":"+(h->hasMultipointSetting()?b(h->getMultipointEnabled()):"null")+"}";}catch(...){release();throw;}}
  auto& x=active();
  if(c=="devices"){arity(a,1);return snapshot();}
  if(c=="switch"||c=="toggle"){arity(a,c=="switch"?2:1);auto start=Clock::now();refresh(x);auto ds=x.getPairedDevices();std::string target;if(c=="switch"){require(addr(a[1]),"Invalid Bluetooth address");target=upper(a[1]);}else{int connected=0,owners=0;for(auto& d:ds)if(d.slot){connected++;if(d.playback)owners++;else target=upper(d.address);}require(connected==2&&owners==1,"Select a source explicitly (no unique alternate source)");}auto it=std::find_if(ds.begin(),ds.end(),[&](const auto& d){return d.slot&&upper(d.address)==target;});require(it!=ds.end(),"Destination not connected");if(it->playback)return "{\"result\":\"already selected\",\"observed\":true,\"totalMs\":"+std::to_string(ms(start))+",\"devices\":"+devices(x)+"}";auto t=Clock::now();int code=x.switchPlaybackDevice(it->address);auto reply=ms(t);bool fresh=false,observed=false;try{refresh(x);fresh=true;for(auto& d:x.getPairedDevices())if(upper(d.address)==target&&d.playback)observed=true;}catch(...){}return "{\"result\":"+q(result_name(code))+",\"code\":"+std::to_string(code)+",\"replyMs\":"+std::to_string(reply)+",\"totalMs\":"+std::to_string(ms(start))+",\"observed\":"+b(observed)+",\"devices\":"+(fresh?devices(x):"null")+"}";}
  if(c=="pin"){arity(a,a.size()==1?1:2);refresh(x,true);if(a.size()==2){bool want=flag(a[1]);if(x.isPlaybackPinned()!=want){int code=x.setPlaybackPinned(want);refresh(x,true);require(code==0&&x.isPlaybackPinned()==want,"Playback lock not verified");}}return b(x.isPlaybackPinned());}
  if(c=="battery"){arity(a,1);return battery();}
  if(c=="anc"){if(a.size()==1)return anc();arity(a,4);auto mode=a[1];require(mode=="nc"||mode=="ambient"||mode=="off","Invalid noise mode");int level=number(a[2],1,20);bool voice=flag(a[3]);anc();link.sendCommand(CommandSerializer::serializeNcAndAsmSettingV2(mode=="off"?NC_ASM_EFFECT::OFF:NC_ASM_EFFECT::ON,mode=="ambient"?NC_ASM_SETTING_TYPE_V2::AMBIENT_SOUND:NC_ASM_SETTING_TYPE_V2::NOISE_CANCELLING,voice&&mode=="ambient"?ASM_ID::VOICE:ASM_ID::NORMAL,(char)level));return anc();}
  if(c=="eq"){if(a.size()==1)return eq();arity(a,7);std::vector<int> vals;for(int i=1;i<7;i++)vals.push_back(number(a[i],-10,10));eq();x.requestEqualizer();x.setEqualizerCustom(vals[0],std::vector<int>(vals.begin()+1,vals.end()));return eq();}
  if(c=="eqoff"){arity(a,1);eq();x.requestEqualizer();x.setEqualizerPreset(EQ_PRESET::OFF);return eq();}
  if(c=="dsee"){if(a.size()==1)return dsee();arity(a,2);bool want=flag(a[1]);dsee();x.requestDsee();x.setDsee(want);return dsee();}
  if(c=="speak"){if(a.size()==1)return speak();arity(a,2);bool want=flag(a[1]);speak();x.probeCapabilities();require(x.hasSpeakToChat(),"Speak-to-Chat unavailable");x.setSpeakToChat(want);return speak();}
  if(c=="wear"||c=="power"||c=="quality"||c=="touch"){
   require(a.size()==1||a.size()==2,"Invalid setting arguments");unsigned char query=0xf6,sub=1,index=2,on=0,off=1;
   if(c=="power"){query=0x26;sub=5;on=0x10;off=0x11;}
   if(c=="quality"){query=0xe6;sub=0;}
   if(c=="touch"){query=0xd6;index=3;bool found=false;for(unsigned char slot=0xd1;slot<=0xd4;slot++){try{auto cap=link.sendCommandAndReadResponse({(char)0xd0,(char)slot,1},0xd1,slot);if(cap.size()>=5&&(unsigned char)cap[4]<=cap.size()-5&&std::string(cap.begin()+5,cap.begin()+5+(unsigned char)cap[4])=="TOUCH_PANEL_SETTING"){sub=slot;found=true;break;}}catch(...) {}}require(found,"Touch panel capability not reported");}
   auto read=[&](){auto r=get(query,sub,query+1);require(r.size()>index&&(index!=3||r[2]==0)&&((unsigned char)r[index]==on||(unsigned char)r[index]==off),"Unsupported setting response");return r;};auto r=read();
   if(a.size()==2){bool want=flag(a[1]);if((unsigned char)r[index]!=(want?on:off)){r[0]=(char)(query+2);r[index]=(char)(want?on:off);link.sendCommand(r);r=read();}}
   return b((unsigned char)r[index]==on);
  }
  if(c=="details"){arity(a,1);x.probeCapabilities();return "{\"firmware\":"+(x.hasFirmware()?q(x.getFirmware()):"null")+",\"codec\":"+(x.hasCodec()?q(x.getCodec()):"null")+",\"diagnostics\":"+q(x.getMultipointDiagnostics())+"}";}
  throw std::runtime_error("Unknown command");
 }
};
// Dedicated process mode. No audio buffers, microphone or Bluetooth commands.
static int meterMain(){
 using Microsoft::WRL::ComPtr;
 HRESULT init=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
 if(FAILED(init))return 1;
 {
  ComPtr<IMMDeviceEnumerator> enumerator;
  CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,IID_PPV_ARGS(enumerator.GetAddressOf()));
  ComPtr<IAudioMeterInformation> meter;
  auto next=Clock::time_point{};
  std::string line;
  while(std::getline(std::cin,line)){
   if(line!="peak")break;
   if(Clock::now()>=next){
    meter.Reset();next=Clock::now()+std::chrono::seconds(1);
    ComPtr<IMMDevice> device;
    if(enumerator&&SUCCEEDED(enumerator->GetDefaultAudioEndpoint(eRender,eMultimedia,device.GetAddressOf()))){
     ComPtr<IPropertyStore> store;
     if(SUCCEEDED(device->OpenPropertyStore(STGM_READ,store.GetAddressOf()))){
      PROPVARIANT name{};bool matches=false;
      if(SUCCEEDED(store->GetValue(PKEY_Device_FriendlyName,&name))&&name.vt==VT_LPWSTR&&name.pwszVal){
       std::wstring value(name.pwszVal);for(auto& c:value)c=static_cast<wchar_t>(std::towupper(c));matches=value.find(L"WH-1000XM5")!=std::wstring::npos;
      }
      PropVariantClear(&name);
      if(matches)device->Activate(__uuidof(IAudioMeterInformation),CLSCTX_ALL,nullptr,reinterpret_cast<void**>(meter.GetAddressOf()));
     }
    }
   }
   float value=0;
   if(meter&&SUCCEEDED(meter->GetPeakValue(&value))&&std::isfinite(value))
    std::cout<<"{\"ok\":true,\"data\":"<<std::clamp(value,0.0f,1.0f)<<"}"<<std::endl;
   else std::cout<<"{\"ok\":true,\"data\":null}"<<std::endl;
  }
 }
 CoUninitialize();return 0;
}
int main(int argc,char** argv){SetConsoleOutputCP(CP_UTF8);if(argc==2&&std::string(argv[1])=="--meter")return meterMain();try{Session s;std::string line;while(std::getline(std::cin,line)){try{std::istringstream in(line);std::vector<std::string>a;for(std::string v;in>>v;)a.push_back(v);auto r=s.run(a);std::cout<<"{\"ok\":true,\"data\":"<<r<<"}"<<std::endl;}catch(const std::exception& e){std::cout<<"{\"ok\":false,\"error\":"<<q(e.what())<<"}"<<std::endl;}}s.release();}catch(const std::exception& e){std::cout<<"{\"ok\":false,\"error\":"<<q(e.what())<<"}"<<std::endl;return 1;}return 0;}
