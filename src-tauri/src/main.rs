#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]
use std::{io::{BufRead, BufReader, Write}, os::windows::process::CommandExt, process::{Child, ChildStdin, Command, Stdio}, sync::{mpsc, Mutex}, time::Duration};
use serde_json::Value;
use tauri::{Emitter, Manager, menu::{Menu, MenuItem}, tray::TrayIconBuilder};

struct Bridge { child: Child, stdin: ChildStdin, rx: mpsc::Receiver<String> }
impl Bridge {
    fn start() -> Result<Self,String> { Self::start_mode(false) }
    fn start_mode(meter:bool) -> Result<Self,String> {
        let exe = std::env::current_exe().map_err(|e|e.to_string())?;
        let dir = exe.parent().ok_or("Missing application directory")?;
        let normal = dir.join("xm5-bridge.exe");
        let dev = dir.join("xm5-bridge-x86_64-pc-windows-msvc.exe");
        let path = if normal.is_file() { normal } else { dev };
        let mut command = Command::new(path);if meter {command.arg("--meter");}
        let mut child = command.creation_flags(0x08000000).stdin(Stdio::piped()).stdout(Stdio::piped()).stderr(Stdio::null()).spawn().map_err(|e|format!("Bluetooth bridge could not start: {e}"))?;
        let stdin=child.stdin.take().ok_or("Missing bridge input")?;
        let stdout=child.stdout.take().ok_or("Missing bridge output")?;
        let (tx,rx)=mpsc::channel();
        std::thread::spawn(move || { for line in BufReader::new(stdout).lines() { match line { Ok(s)=>if tx.send(s).is_err(){break}, Err(_)=>break } } });
        Ok(Self{child,stdin,rx})
    }
    fn request(&mut self, line:&str)->Result<Value,String>{
        writeln!(self.stdin,"{line}").and_then(|_|self.stdin.flush()).map_err(|e|format!("transport: {e}"))?;
        let raw=self.rx.recv_timeout(if line=="peak"{Duration::from_secs(2)}else{Duration::from_secs(35)}).map_err(|e|format!("transport: bridge timed out or closed ({e})"))?;
        let val:Value=serde_json::from_str(&raw).map_err(|e|format!("transport: invalid bridge response ({e})"))?;
        if val["ok"].as_bool()==Some(true){Ok(val["data"].clone())}else{Err(val["error"].as_str().unwrap_or("Unknown Bluetooth error").to_string())}
    }
}
impl Drop for Bridge {fn drop(&mut self){let _=self.child.kill();let _=self.child.wait();}}
#[derive(Default)]
struct Backend(Mutex<Option<Bridge>>);
#[derive(Default)]
struct MeterBackend(Mutex<Option<Bridge>>);
#[derive(Default)]
struct FullSize(Mutex<Option<tauri::LogicalSize<f64>>>);
#[tauri::command]
async fn audio_peak(app:tauri::AppHandle,enabled:bool)->Result<Value,String>{tauri::async_runtime::spawn_blocking(move||{let state=app.state::<MeterBackend>();let mut slot=state.0.lock().map_err(|_|"Audio meter unavailable")?;if !enabled{*slot=None;return Ok(Value::Null);}if slot.is_none(){*slot=Some(Bridge::start_mode(true)?);}let r=slot.as_mut().unwrap().request("peak");if r.is_err(){*slot=None;}r}).await.map_err(|e|e.to_string())?}
// Native clipping, not just a CSS border. The region is in physical pixels.
// Cache the geometry before calling SetWindowRgn, which can send position messages.
mod silhouette {
 use std::{cell::Cell,ffi::c_void};
 type Handle=*mut c_void;
 #[repr(C)] struct Rect{left:i32,top:i32,right:i32,bottom:i32}
 #[link(name="user32")]
 extern "system"{
  fn GetWindowRect(hwnd:Handle,rect:*mut Rect)->i32;
  fn GetDpiForWindow(hwnd:Handle)->u32;
  fn IsZoomed(hwnd:Handle)->i32;
  fn IsIconic(hwnd:Handle)->i32;
  fn SetWindowRgn(hwnd:Handle,region:Handle,redraw:i32)->i32;
 }
 #[link(name="gdi32")]
 extern "system"{
  fn CreateRoundRectRgn(left:i32,top:i32,right:i32,bottom:i32,ellipse_width:i32,ellipse_height:i32)->Handle;
  fn DeleteObject(object:Handle)->i32;
 }
 thread_local!{static LAST:Cell<(usize,i32,i32,i32,bool)>=Cell::new((0,0,0,0,false));}
 pub fn refresh(hwnd:Handle){
  if hwnd.is_null(){return;}
  unsafe{
   if IsIconic(hwnd)!=0{return;}
   let mut rect=Rect{left:0,top:0,right:0,bottom:0};
   if GetWindowRect(hwnd,&mut rect)==0{return;}
   let w=rect.right-rect.left;let h=rect.bottom-rect.top;
   if w<=0||h<=0{return;}
   let dpi=GetDpiForWindow(hwnd).max(96);
   let diameter=((40.0*dpi as f64/96.0).round() as i32).min(w).min(h);
   let maximized=IsZoomed(hwnd)!=0;
   let key=(hwnd as usize,w,h,diameter,maximized);
   if LAST.with(|c|c.replace(key))==key{return;}
   let region=if maximized{std::ptr::null_mut()}else{CreateRoundRectRgn(0,0,w,h,diameter,diameter)};
   if !maximized&&region.is_null(){LAST.with(|c|c.set((0,0,0,0,false)));return;}
   if SetWindowRgn(hwnd,region,1)==0{
    if !region.is_null(){DeleteObject(region);}
    LAST.with(|c|c.set((0,0,0,0,false)));
    eprintln!("Native rounded window region unavailable");
   }
   // On success Windows owns the region. Never delete it here.
  }
 }
}
// All screen bounds are physical coordinates, including negative monitor origins.
// Save the full logical size so a monitor DPI change does not shrink or inflate it.
fn fit_window(x:i32,y:i32,w:u32,h:u32,left:i32,top:i32,area_w:u32,area_h:u32)->(i32,i32,u32,u32){
 let w=w.min(area_w.max(1));let h=h.min(area_h.max(1));
 let right=left as i64+area_w as i64-w as i64;
 let bottom=top as i64+area_h as i64-h as i64;
 let x=(x as i64).clamp(left as i64,right.max(left as i64)) as i32;
 let y=(y as i64).clamp(top as i64,bottom.max(top as i64)) as i32;
 (x,y,w,h)
}
#[tauri::command]
fn compact_mode(window:tauri::WebviewWindow,app:tauri::AppHandle,compact:bool)->Result<(),String>{
 let state=app.state::<FullSize>();let mut old=state.0.lock().map_err(|_|"Window state unavailable")?;
 let change=(||->tauri::Result<()>{
  if compact&&old.is_none(){*old=Some(window.inner_size()?.to_logical::<f64>(window.scale_factor()?));}
  if window.is_maximized()?{window.unmaximize()?;}
  let current=window.outer_position()?;
  let monitor=match window.current_monitor()?{Some(m)=>Some(m),None=>window.primary_monitor()?};
  let target=if compact{tauri::LogicalSize::new(390.,480.)}else{old.unwrap_or(tauri::LogicalSize::new(1040.,800.))};
  let minimum=if compact{tauri::LogicalSize::new(350.,420.)}else{tauri::LogicalSize::new(650.,570.)};
  window.set_resizable(true)?;
  window.set_min_size(None::<tauri::LogicalSize<f64>>)?;
  if let Some(m)=monitor{
   let a=m.work_area();let scale=m.scale_factor();
   let desired=target.to_physical::<u32>(scale);let min=minimum.to_physical::<u32>(scale);
   let (x,y,w,h)=fit_window(current.x,current.y,desired.width,desired.height,a.position.x,a.position.y,a.size.width,a.size.height);
   window.set_position(tauri::PhysicalPosition::new(x,y))?;
   window.set_size(tauri::PhysicalSize::new(w,h))?;
   window.set_min_size(Some(tauri::PhysicalSize::new(min.width.min(a.size.width.max(1)),min.height.min(a.size.height.max(1)))))?;
  }else{
   window.set_size(target)?;window.set_min_size(Some(minimum))?;
  }
  window.set_always_on_top(compact)?;
  window.set_resizable(!compact)?;
  if !compact{window.set_maximizable(true)?;*old=None;}
  Ok(())
 })();change.map_err(|e|e.to_string())
}
#[cfg(test)]
mod window_fit_tests{
 use super::fit_window;
 #[test] fn bottom_right_expand(){assert_eq!(fit_window(1550,700,1040,800,0,0,1920,1040),(880,240,1040,800));}
 #[test] fn negative_monitor_origin(){assert_eq!(fit_window(-400,900,1000,800,-1920,0,1920,1040),(-1000,240,1000,800));}
 #[test] fn compact_on_bottom_right(){assert_eq!(fit_window(1830,950,390,480,0,0,1920,1040),(1530,560,390,480));}
 #[test] fn compact_at_150_percent(){assert_eq!(fit_window(1450,800,585,720,0,0,1920,1040),(1335,320,585,720));}
 #[test] fn oversized_on_small_screen(){assert_eq!(fit_window(200,100,1600,1200,0,40,1280,720),(0,40,1280,720));}
}
// A narrow command allowlist; no generic shell execution from the webview.
fn validated(op:&str,args:&[String])->bool{
    if args.iter().any(|s|s.is_empty()||s.len()>32||!s.bytes().all(|b|b.is_ascii_alphanumeric()||b==b':'||b==b'-')){return false;}
    match op {"discover"|"devices"|"battery"|"details"|"toggle"|"release"|"eqoff"=>args.is_empty(),"open"|"switch"=>args.len()==1,"pin"|"speak"|"dsee"|"wear"|"power"|"quality"|"touch"=>args.len()<=1,"anc"=>args.is_empty()||args.len()==3,"eq"=>args.is_empty()||args.len()==6,_=>false}
}
#[tauri::command]
async fn bluetooth(app:tauri::AppHandle,op:String,args:Vec<String>)->Result<Value,String>{
    if !validated(&op,&args){return Err("Invalid Bluetooth command".into());}
    tauri::async_runtime::spawn_blocking(move||{
        let state=app.state::<Backend>();let mut slot=state.0.lock().map_err(|_|"Bluetooth worker unavailable")?;
        if op=="release" { *slot=None;return Ok(Value::Null); }
        if slot.is_none(){*slot=Some(Bridge::start()?);}
        let line=std::iter::once(op.as_str()).chain(args.iter().map(String::as_str)).collect::<Vec<_>>().join(" ");
        let result=slot.as_mut().unwrap().request(&line);
        if matches!(&result,Err(s) if s.starts_with("transport:")){*slot=None;}
        result
    }).await.map_err(|e|e.to_string())?
}
#[tauri::command]
fn release_build()->bool{option_env!("XM5_SIGNED_RELEASE")==Some("1")}
#[tauri::command]
fn release_history()->Result<(),String>{
    let repo=option_env!("GITHUB_REPOSITORY").ok_or("Release history is available in official builds")?;
    if !release_build()||repo.split('/').count()!=2||!repo.bytes().all(|b|b.is_ascii_alphanumeric()||b"-_./".contains(&b)){return Err("Invalid release repository".into());}
    Command::new("explorer.exe").arg(format!("https://github.com/{repo}/releases")).spawn().map_err(|e|e.to_string())?;Ok(())
}
fn show(app:&tauri::AppHandle){if let Some(w)=app.get_webview_window("main"){let _=w.show();let _=w.unminimize();let _=w.set_focus();}}
fn main(){
    let mut builder=tauri::Builder::default().plugin(tauri_plugin_single_instance::init(|app,_,_|show(app))).plugin(tauri_plugin_global_shortcut::Builder::new().build());
    if release_build(){builder=builder.plugin(tauri_plugin_updater::Builder::new().build());}
    builder.manage(Backend::default()).manage(MeterBackend::default()).manage(FullSize::default()).invoke_handler(tauri::generate_handler![bluetooth,release_build,release_history,audio_peak,compact_mode]).setup(|app|{
        let open=MenuItem::with_id(app,"open","Open controller",true,None::<&str>)?;
        let toggle=MenuItem::with_id(app,"toggle","Switch audio source",true,None::<&str>)?;
        let refresh=MenuItem::with_id(app,"refresh","Refresh connection",true,None::<&str>)?;
        let release=MenuItem::with_id(app,"release","Release headphone control",true,None::<&str>)?;
        let exit=MenuItem::with_id(app,"exit","Quit",true,None::<&str>)?;
        let menu=Menu::with_items(app,&[&open,&toggle,&refresh,&release,&exit])?;
        TrayIconBuilder::new().icon(app.default_window_icon().unwrap().clone()).tooltip("xmvolta").menu(&menu).on_menu_event(|app,event|match event.id.as_ref(){
            "open"=>show(app),"toggle"|"refresh"|"release"=>{let _=app.emit("tray-action",event.id.as_ref());},"exit"=>{let state=app.state::<Backend>();if let Ok(mut s)=state.0.try_lock(){*s=None;}let meter=app.state::<MeterBackend>();if let Ok(mut s)=meter.0.try_lock(){*s=None;}app.exit(0);},_=>{}
        }).build(app)?;
        if let Some(w)=app.get_webview_window("main"){if let Ok(hwnd)=w.hwnd(){silhouette::refresh(hwnd.0 as *mut std::ffi::c_void);}}
        Ok(())
    }).on_window_event(|w,e|{if w.label()=="main"{match e{tauri::WindowEvent::Resized(_)|tauri::WindowEvent::ScaleFactorChanged{..}=>{if let Ok(hwnd)=w.hwnd(){silhouette::refresh(hwnd.0 as *mut std::ffi::c_void);}},tauri::WindowEvent::CloseRequested{api,..}=>{api.prevent_close();let _=w.hide();},_=>{}}}}).run(tauri::generate_context!()).expect("Desktop application failed");
}
