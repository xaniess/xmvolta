#include <windows.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <propsys.h>
#include <wrl/client.h>
#include <initguid.h>
#include <functiondiscoverykeys_devpkey.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cwctype>
#include <iostream>
#include <string>
using Clock = std::chrono::steady_clock;
// Dedicated process mode. No audio buffers, microphone or Bluetooth commands.
int meterMain(){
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
