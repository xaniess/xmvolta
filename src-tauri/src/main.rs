#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]
use std::{io::{BufRead, BufReader, Write}, os::windows::process::CommandExt, process::{Child, ChildStdin, Command, Stdio}, sync::{mpsc, Mutex}, time::Duration};
use serde_json::Value;
use tauri::{Emitter, Manager, menu::{Menu, MenuItem}, tray::TrayIconBuilder};

struct Bridge { child: Child, stdin: ChildStdin, rx: mpsc::Receiver<String> }
impl Bridge {
    fn start() -> Result<Self,String> {
        let exe = std::env::current_exe().map_err(|e|e.to_string())?;
        let dir = exe.parent().ok_or("Missing application directory")?;
        let normal = dir.join("xm5-bridge.exe");
        let dev = dir.join("xm5-bridge-x86_64-pc-windows-msvc.exe");
        let path = if normal.is_file() { normal } else { dev };
        let mut child = Command::new(path).creation_flags(0x08000000).stdin(Stdio::piped()).stdout(Stdio::piped()).stderr(Stdio::null()).spawn().map_err(|e|format!("Bluetooth bridge could not start: {e}"))?;
        let stdin=child.stdin.take().ok_or("Missing bridge input")?;
        let stdout=child.stdout.take().ok_or("Missing bridge output")?;
        let (tx,rx)=mpsc::channel();
        std::thread::spawn(move || { for line in BufReader::new(stdout).lines() { match line { Ok(s)=>if tx.send(s).is_err(){break}, Err(_)=>break } } });
        Ok(Self{child,stdin,rx})
    }
    fn request(&mut self, line:&str)->Result<Value,String>{
        writeln!(self.stdin,"{line}").and_then(|_|self.stdin.flush()).map_err(|e|format!("transport: {e}"))?;
        let raw=self.rx.recv_timeout(Duration::from_secs(35)).map_err(|e|format!("transport: bridge timed out or closed ({e})"))?;
        let val:Value=serde_json::from_str(&raw).map_err(|e|format!("transport: invalid bridge response ({e})"))?;
        if val["ok"].as_bool()==Some(true){Ok(val["data"].clone())}else{Err(val["error"].as_str().unwrap_or("Unknown Bluetooth error").to_string())}
    }
}
impl Drop for Bridge {fn drop(&mut self){let _=self.child.kill();let _=self.child.wait();}}
#[derive(Default)]
struct Backend(Mutex<Option<Bridge>>);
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
    builder.manage(Backend::default()).invoke_handler(tauri::generate_handler![bluetooth,release_build,release_history]).setup(|app|{
        let open=MenuItem::with_id(app,"open","Open controller",true,None::<&str>)?;
        let toggle=MenuItem::with_id(app,"toggle","Switch audio source",true,None::<&str>)?;
        let refresh=MenuItem::with_id(app,"refresh","Refresh connection",true,None::<&str>)?;
        let release=MenuItem::with_id(app,"release","Release headphone control",true,None::<&str>)?;
        let exit=MenuItem::with_id(app,"exit","Quit",true,None::<&str>)?;
        let menu=Menu::with_items(app,&[&open,&toggle,&refresh,&release,&exit])?;
        TrayIconBuilder::new().icon(app.default_window_icon().unwrap().clone()).tooltip("lūtera xm5").menu(&menu).on_menu_event(|app,event|match event.id.as_ref(){
            "open"=>show(app),"toggle"|"refresh"|"release"=>{let _=app.emit("tray-action",event.id.as_ref());},"exit"=>{let state=app.state::<Backend>();if let Ok(mut s)=state.0.try_lock(){*s=None;}app.exit(0);},_=>{}
        }).build(app)?;
        Ok(())
    }).on_window_event(|w,e|{if let tauri::WindowEvent::CloseRequested{api,..}=e{api.prevent_close();let _=w.hide();}}).run(tauri::generate_context!()).expect("Desktop application failed");
}
