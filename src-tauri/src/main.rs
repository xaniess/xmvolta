#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]
use std::sync::Mutex;
use tauri::Manager;
#[derive(Default)]
struct FullSize(Mutex<Option<tauri::LogicalSize<f64>>>);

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
  window.set_decorations(false)?;
  if !compact{*old=None;}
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

#[tauri::command]
fn exit_capture(app:tauri::AppHandle){app.exit(0);}
fn main(){
 tauri::Builder::default()
  .manage(FullSize::default())
  .invoke_handler(tauri::generate_handler![compact_mode,exit_capture])
  .run(tauri::generate_context!()).expect("Studio capture failed");
}
