/*
 Blocky Bird V14.3.6 — 602040 2.50 mm nominal support-to-battery gap
 Actual battery measured 5.95 mm thick; electronics/battery/wires stacked 13.0 mm.
 Main PCB support z=10.60 mm; measured battery top z=8.10 mm; nominal gap 2.50 mm.
 IMPORTANT: USB-end support ledges have lowered positions (1.50/1.70 mm gaps).
 Deepest PCB underside components descend 3.70 mm, so horizontal non-overlap
 with the battery MUST be confirmed physically. No safety clearance is established
 for components overlapping the pack in XY. Pack size/board positions not measured.
 Only battery base h and vertical clearance change. Top, games buttons and
 proven reset-D geometry, screw pattern and horizontal battery placement unchanged.
 */
/* BLOCKY BIRD | PRINT-READY ENCLOSURE — FINAL
    Original ESP32-D0WD TENSTAR/LILYGO 1.14 in T-Display (not S3)
    Parts: shared front, USB-only base, 102050 battery base,
    upper/lower game caps and proven reset button D.
    part selection examples:
      -D 'part="top"'             -D 'part="bottom_slim"'
      -D 'part="bottom_battery"'  -D 'part="game_button_upper"'
      -D 'part="game_button_lower"'  -D 'part="reset_button"'
    Assembly visuals: -D 'part="assembly_slim"'
    All dimensions in millimetres. See ../README.md for printing guidance.
*/
$fn = 64;
part = "assembly_battery";
case_l=59.2;
case_w=31.2;
case_radius=2.5;
wall=1.8;
floor_t=1.9;
face_t=2.85;
slim_h=9.85;
battery_h=14.05; // 2.50 mm nominal bare-PCB support to actual battery top (8.10 mm); NOT safe for underside-component overlap
board_below_lip=3.45;
pcb_l=51.60;
pcb_w=25.50;
pcb_t=1.20;
measured_screen_h=3.55;
measured_tact_top_h=3.90;
measured_usb_top_h=4.40;
measured_underpcb_drop=3.70;
pcb_clearance=.38;
case_cx=1.10;
screw_key_x=28.40;
screw_usb_x=-26.15;
screw_usb_y=13.30;
screw_boss_r=1.78;
screw_key_boss_r=1.90;
screw_pilot_d=1.55;
screw_clearance_d=2.50;
screw_head_d=4.10;
screw_head_depth=.80;
lip_h=1.16;
lip_w=1.48;
lip_center_y=13.52;
screen_x=3.8;
screen_y=0;
screen_button_edge_mask=1.70;
screen_visible_center_x=screen_x+screen_button_edge_mask/2;
screen_open_l=31.20-screen_button_edge_mask;
screen_open_w=17.90;
bevel_outer_l=32.10-screen_button_edge_mask;
bevel_outer_w=18.80;
bevel_depth=.64;
display_relief_l=32.60;
display_relief_w=19.10;
display_lip_t=.64;
button_x=-21.95;
button_bore_shift_usb=-.20;
button_bore_x=button_x-button_bore_shift_usb;
button_upper_y=8.28;
button_lower_y=-8.28;
button_hole_d=6.45;
button_flat_distance=2.05;
button_face_flat_distance=1.70;
button_face_d=5.70;
button_collar_d=9.40;
button_collar_y_scale=.69;
button_collar_floor_z=face_t-.25;
button_collar_end_z=face_t+1.15;
button_nest_start_z=face_t+.11;
button_plunger_well_side=2.75;
button_plunger_well_top_z=button_nest_start_z;
button_nest_corner_r=.90;
button_nest_side=5.30;
button_nest_mouth=5.65;
button_nest_r=.33;
button_nest_leadin_z=face_t+.40;
button_recess_d=6.70;
button_contact_z=button_nest_start_z;
button_protrude=.15;
texture_pitch=1.65;
texture_w=.74;
texture_depth=.28;
reset_x=-13.85;
cell_l=40;
cell_w=20;
cell_t=5.95; // measured battery thickness
reserved_l=43.5; // illustrative protected pack, NOT a guaranteed supplier size
reserved_w=22.0;
reserved_t=6.25; // 5.95 mm measured pack plus 0.30 mm allowance
cell_center_x=.25;
eye_x=35.1;
eye_y=0;
eye_outer_d=10.4;
eye_hole_d=4.6;
eye_height=5.0;
usb_external_w=11.20;
usb_internal_w=9.50;
usb_mouth_end_x=-26.20;
usb_throat_start_x=-26.30;
usb_throat_end_x=-20.80;
usb_slide_end_x=-17.00;
usb_slide_end_w=9.50;
usb_slide_overlap=.18;
usb_roof_t=.85;
usb_port_bottom_clearance=1.00;
module rr2(l,w,r){ offset(r=r) square([l-2*r,w-2*r],center=true); }
module rr(l,w,h,r){ linear_extrude(height=h) rr2(l,w,r); }
pcb_cavity_l=52.70;
pcb_cavity_w=26.40;
pcb_cavity_x=.25;
front_edge_chamfer=.55;
back_edge_chamfer=.65;
module case_rr(h){ translate([case_cx,0,0]) rr(case_l,case_w,h,case_radius); }
module shell_beveled(h,b){
   union(){
       translate([case_cx,0,0])
         linear_extrude(height=b+.01,
            scale=[case_l/(case_l-2*b),case_w/(case_w-2*b)])
            rr2(case_l-2*b,case_w-2*b,case_radius-b);
       translate([0,0,b]) case_rr(h-b);
   }
}
module case_rr_inner(h){ translate([pcb_cavity_x,0,0]) rr(pcb_cavity_l,pcb_cavity_w,h,1.2); }
module screw_pts(){
  translate([screw_key_x,0,0]) children();
  for(yy=[-screw_usb_y,screw_usb_y])
      translate([screw_usb_x,yy,0]) children();
}
module screw_bosses(h){
  translate([screw_key_x,0,0]) cylinder(h=h,r=screw_key_boss_r);
  for(yy=[-screw_usb_y,screw_usb_y])
      translate([screw_usb_x,yy,0]) cylinder(h=h,r=screw_boss_r);
}
module locating_lips(){
    for(yy=[-lip_center_y,lip_center_y],xx=[-2.0,15.3]) {
        hull() {
            translate([xx,yy,face_t]) rr(9.0,lip_w,.18,.25);
            translate([xx,yy,face_t+lip_h-.14]) rr(8.0,lip_w-.30,.14,.23);
        }
    }
}
module d_button_outline(d, flat, side){
    intersection(){
        circle(d=d, $fn=96);
        if(side>0) translate([-d,-flat]) square([2*d,2*d]);
        else translate([-d,-2*d+flat]) square([2*d,2*d]);
    }
}
module face_top(){
    difference() {
        union(){
            shell_beveled(face_t,front_edge_chamfer);
            for(xx=[-11.2,18.4], yy=[-12.08,12.08])
                translate([xx,yy,face_t]) rr(3.0,.80,board_below_lip-pcb_t-.10,.22);
            locating_lips();
        }
        translate([screen_visible_center_x,screen_y,-.3])
            rr(screen_open_l,screen_open_w,face_t+.65,.7);
        hull() {
            translate([screen_visible_center_x,screen_y,-.08])
                rr(bevel_outer_l,bevel_outer_w,.05,.94);
            translate([screen_visible_center_x,screen_y,bevel_depth-.025])
                rr(screen_open_l,screen_open_w,.05,.7);
        }
        translate([screen_x,screen_y,display_lip_t])
            rr(display_relief_l,display_relief_w,face_t-display_lip_t+.55,.8);
        translate([case_cx-case_l/2-.5,-usb_external_w/2,usb_roof_t])
            cube([usb_mouth_end_x-(case_cx-case_l/2-.5),usb_external_w,face_t-usb_roof_t+.8]);
        translate([usb_throat_start_x,-usb_internal_w/2,usb_roof_t])
            cube([usb_throat_end_x-usb_throat_start_x,usb_internal_w,face_t-usb_roof_t+.8]);
        translate([usb_throat_end_x-usb_slide_overlap,-usb_internal_w/2,usb_roof_t])
            cube([usb_slide_end_x-(usb_throat_end_x-usb_slide_overlap),
                  usb_internal_w,face_t-usb_roof_t+.8]);
        for(yy=[button_lower_y,button_upper_y]){
            translate([button_bore_x-.30,yy+sign(yy)*.32,face_t-1.12])
                scale([1,.74,1]) cylinder(h=1.40,d=10.55,$fn=96);
        }
        for(yy=[button_lower_y,button_upper_y]){
            translate([button_bore_x,yy,-.3])
                linear_extrude(height=face_t+.65)
                    d_button_outline(button_hole_d,button_flat_distance,sign(yy));
            translate([button_bore_x,yy,face_t-.32])
                linear_extrude(height=.50)
                    d_button_outline(button_hole_d+.36,
                                     button_flat_distance+.12,sign(yy));
        }
        translate([reset_x-2.85,12.55,face_t-.82])
            cube([5.70,1.85,lip_h+1.0]);
        screw_pts(){
            translate([0,0,-.3]) cylinder(h=face_t+4.4,d=screw_clearance_d);
        }
    }
}
module game_button_local(side=1){
    difference(){
        union(){
            intersection(){
                union(){
                    translate([0,0,-button_protrude])
                        cylinder(h=.23,d1=button_face_d-.30,d2=button_face_d);
                    translate([0,0,-button_protrude+.23])
                        cylinder(h=face_t+button_protrude-.23+.08,d=button_face_d);
                }
                translate([0,0,-button_protrude-.40])
                    linear_extrude(height=face_t+button_protrude+.90)
                        d_button_outline(30.0,button_face_flat_distance,side);
            }
            translate([-.30,0,button_collar_floor_z])
                scale([1,button_collar_y_scale,1])
                    cylinder(h=button_collar_end_z-button_collar_floor_z,
                             d=button_collar_d);
        }
        translate([button_x-button_bore_x,0,button_nest_start_z])
            linear_extrude(height=button_collar_end_z-button_nest_start_z+.10)
                rr2(button_nest_side,button_nest_side,button_nest_corner_r);
        hull(){
            translate([button_x-button_bore_x,0,button_collar_end_z-.25])
                linear_extrude(height=.015)
                    rr2(button_nest_side,button_nest_side,button_nest_corner_r);
            translate([button_x-button_bore_x,0,button_collar_end_z+.01])
                linear_extrude(height=.015)
                    rr2(button_nest_mouth,button_nest_mouth,button_nest_corner_r+.40);
        }
    }
}
module game_button_print(side=1){
    translate([0,0,button_collar_end_z]) rotate([180,0,0]) game_button_local(side);
}
module keyring_lug(h){
    difference(){
        linear_extrude(height=min(eye_height,h))
        hull(){
            translate([28.85,0]) circle(r=2.8);
            translate([eye_x,eye_y]) circle(d=eye_outer_d);
        }
        translate([eye_x,eye_y,-.15])
            cylinder(h=eye_height+.3,d=eye_hole_d);
    }
}
module board_supports(board_z,with_battery){
    for(s=[-1,1], xx=[-22,-4,11.5,22]) {
        len = (xx==11.5 ? 8.5 : xx==22 ? 4.5 : 5.5);
        height_drop = xx==-22 ? (s>0 ? .30 : .50) : 0.0;
        sh = board_z-height_drop;
        translate([xx,s*13.2,floor_t])
            rr(len,1.10,sh-floor_t,.20);
        translate([xx,s*12.55,sh-1.02])
            rr(len,2.45,1.02,.20);
        hull(){
            translate([xx,s*13.35,sh-2.15]) rr(len,1.0,.15,.18);
            translate([xx,s*12.55,sh-1.02]) rr(len,2.45,.12,.20);
        }
    }
}
reset_slot_x=8.10;
reset_ear_pocket_x=10.90;
reset_slot_depth=3.40;
reset_contact_gap=.25;
reset_face_w=7.10;
reset_face_h=3.05;
module reset_slot_cuts(h){
    outside_y=-case_w/2;
    translate([reset_x-reset_slot_x/2,outside_y-.25,h-reset_slot_depth])
        cube([reset_slot_x,wall+1.20,reset_slot_depth+1]);
    translate([reset_x-reset_ear_pocket_x/2,outside_y+1.25,h-reset_slot_depth])
        cube([reset_ear_pocket_x,wall+.20,reset_slot_depth+1]);
}
module reset_button_local(h){
    advance=0.50;
    outside_y=-case_w/2;
    zc=h-1.65;
    shoe_back=-15.55;
    shoe_front=-14.35+advance;
    union(){
        translate([reset_x,outside_y-.60,zc-.06])
            cube([7.10,1.20,3.17],center=true);
        translate([reset_x,-15.30,zc])
            cube([6.25,1.10,2.95],center=true);
        translate([reset_x,(shoe_back+shoe_front)/2,zc+.35])
            cube([3.30,shoe_front-shoe_back,1.40],center=true);
        for(side=[-1,1]){
            translate([reset_x+side*2.78,-14.75,zc])
                cube([1.98,1.75,2.85],center=true);
            translate([reset_x+side*2.96,(-14.615-13.70)/2,zc])
                cube([1.75,.915,2.85],center=true);
            translate([reset_x+side*3.78,(-14.20-13.65)/2,zc])
                cube([2.50,.55,2.85],center=true);
            translate([reset_x+side*3.20,(-14.55-13.65)/2,zc])
                cube([1.55,.90,2.85],center=true);
        }
    }
}
module reset_button_print(){
    translate([0,0,case_w/2+1.20])
        rotate([90,0,0])
            translate([-reset_x,0,-(slim_h-1.65)])
                reset_button_local(slim_h);
}
module locating_lip_seats(h){
    for(yy=[-lip_center_y,lip_center_y],xx=[-2.0,15.3])
        translate([xx,yy,h-1.38]) rr(10.75,lip_w+.44,1.73,.24);
}
module battery_stops(){
}
module rear_bottom(h,with_battery){
    board_z=h-board_below_lip;
    union(){
    difference(){
        union(){
            difference(){
                shell_beveled(h,back_edge_chamfer);
                translate([0,0,floor_t])
                    case_rr_inner(h+.35);
            }
            keyring_lug(h);
            screw_bosses(h);
            board_supports(board_z,with_battery);
            if(with_battery) battery_stops();
        }
        screw_pts() translate([0,0,1.85]) cylinder(h=h+.45,d=screw_pilot_d);
        translate([case_cx-case_l/2-.35,-usb_external_w/2,
                   board_z+pcb_t-usb_port_bottom_clearance])
            cube([usb_mouth_end_x-(case_cx-case_l/2-.35),usb_external_w,h+2]);
        translate([usb_throat_start_x,-usb_internal_w/2,
                   board_z+pcb_t-usb_port_bottom_clearance])
            cube([usb_throat_end_x-usb_throat_start_x,usb_internal_w,h+2]);
        reset_slot_cuts(h);
        locating_lip_seats(h);
    }
    }
}
module board_mock(h){
    z=h-board_below_lip;
    color([.055,.37,.23]) translate([0,0,z])
       linear_extrude(height=pcb_t)
          polygon(points=[[-pcb_l/2,-pcb_w/2+2.0],[-pcb_l/2+2.0,-pcb_w/2],
             [pcb_l/2,-pcb_w/2],[pcb_l/2,pcb_w/2],
             [-pcb_l/2+2.0,pcb_w/2],[-pcb_l/2,pcb_w/2-2.0]]);
    color([.07,.10,.14]) translate([screen_x,0,z+pcb_t])
        rr(32.0,19.0,2.15,.55);
    color([.10,.62,.95]) translate([screen_x,0,z+pcb_t+2.15])
        rr(29.5,16.4,.18,.2);
    for(yy=[button_lower_y,button_upper_y]) {
        color([.72,.78,.8]) translate([button_x,yy,z+pcb_t])
            rr(4.65,4.65,2.30,.30);
        color([.91,.91,.91]) translate([button_x,yy,z+pcb_t+2.30])
            cylinder(h=.40,d=2.3);
    }
    color([.7,.73,.78]) translate([-pcb_l/2-1.2,-8.94/2,z+pcb_t])
        cube([5.5,8.94,3.20]);
    color([.74,.75,.75]) translate([reset_x,-13.35,z+1.65])
        cube([2.0,1.5,2.0],center=true);
}
module battery_mock(){
    color([.92,.65,.18,.90]) translate([cell_center_x,0,floor_t+.4])
        rr(cell_l,cell_w,cell_t,1.1);
    color([.12,.16,.19]) translate([24.3,0,floor_t+.8]) rr(1.8,19.5,reserved_t,.2);
    color([.8,.16,.10]) translate([26.0,2.1,floor_t+2.7])
        rotate([0,90,0]) cylinder(h=3.4,d=.7,$fn=12);
    color([.1,.1,.15]) translate([26.0,-2.1,floor_t+2.7])
        rotate([0,90,0]) cylinder(h=3.4,d=.7,$fn=12);
}
function button_seating_drop(hh=2.30) =
    (face_t-button_nest_start_z)-(-board_below_lip+pcb_t+hh+.45);
module installed_top(h){
    translate([0,0,h+face_t]) rotate([180,0,0]) children();
}
module assembly(h,battery=false,explode=0){
    color([.20,.25,.31]) rear_bottom(h,battery);
    if(battery) battery_mock();
    board_mock(h);
    installed_top(h+explode){
        color([.31,.36,.44]) face_top();
        for(yy=[button_lower_y,button_upper_y])
            color([.24,.77,.42]) translate([button_bore_x,yy,button_seating_drop(2.30)]) game_button_local(sign(yy));
    }
    color([.92,.25,.17]) reset_button_local(h);
}
module pcb_usb_end_fit_coupon(){
    intersection(){
        rear_bottom(slim_h,false);
        translate([-28.9,-15.7,-.10]) cube([13.0,31.4,slim_h+.35]);
    }
}
module usb_port_section_coupon() {
    intersection() {
        rear_bottom(slim_h,false);
        translate([-29.3,-7.4,0]) cube([8.8,14.8,slim_h+.1]);
    }
}
module reset_slot_section_coupon() {
    intersection() {
        rear_bottom(slim_h,false);
        translate([reset_x-7.0,-15.7,0]) cube([14,4.0,slim_h+.1]);
    }
}
module screen_bevel_fit_coupon(){
    intersection() {
        face_top();
        translate([screen_x-18,-11.7,-.1])
            cube([36,23.4,face_t+2]);
    }
}
module usb_slide_fit_coupon(){
    intersection(){
        face_top();
        translate([case_cx-case_l/2-.5,-case_w/2-.3,-.1])
            cube([15.8,case_w+.6,face_t+3]);
    }
}
module usb_port_fit_gauge(){
    linear_extrude(height=1.6)
        difference(){
            rr2(16,10,1.4);
            square([usb_external_w,4.3],center=true);
        }
}
module button_offset_preview(){
    color([.20,.29,.33]) face_top();
    for(yy=[button_lower_y,button_upper_y]) {
        color([.15,.42,.96]) translate([button_x,yy,face_t+.02])
            cylinder(h=.05,d=.70);
    }
}
module usb_roof_section(){
    intersection(){face_top();
        translate([case_cx-case_l/2-.2,-5.3,-.05])
            cube([8.6,10.6,face_t+.25]);}
}
module print_plate(h,battery=false){
    translate([38,23,0]) face_top();
    translate([38,66,0]) rear_bottom(h,battery);
    translate([83,14,0]) game_button_print(1);
    translate([83,29,0]) game_button_print(-1);
    translate([83,46,0]) reset_button_print();
}
module battery_size_gauge(){
    rr(40.0,20.0,cell_t,1.2);
}
module protected_battery_gauge(){
    rr(reserved_l,reserved_w,reserved_t,1.0);
}
module protected_battery_mock(){
    translate([cell_center_x,0,floor_t+.25]) protected_battery_gauge();
}
module screw_corner_fit_gauge(){
    translate([33,20,0]) intersection(){
        rear_bottom(slim_h,false);
        translate([screw_usb_x,screw_usb_y,slim_h/2]) cube([8,8,slim_h+1],center=true);
    }
    translate([33,33,0]) intersection(){
        face_top();
        translate([screw_usb_x,screw_usb_y,face_t/2]) cube([8,8,face_t+1],center=true);
    }
}
module reset_fit_gauge(){
    difference(){
        translate([reset_x-8.0,-case_w/2,0]) cube([16,wall+.40,4.8]);
        translate([reset_x-reset_slot_x/2,-case_w/2-.3,1.0])
            cube([reset_slot_x,wall+.85,4.4]);
        translate([reset_x-reset_ear_pocket_x/2,-case_w/2+1.25,1.0])
            cube([reset_ear_pocket_x,wall+.30,4.4]);
    }
}
module usb_9p5_gauge(){
    xmin=case_cx-case_l/2;
    difference(){
        translate([xmin,-8.0,0]) cube([14.7,16.0,face_t]);
        translate([xmin-.15,-usb_external_w/2,usb_roof_t])
            cube([usb_mouth_end_x-xmin+.15,usb_external_w,face_t]);
        translate([usb_throat_start_x,-usb_internal_w/2,usb_roof_t])
            cube([usb_slide_end_x-usb_throat_start_x,usb_internal_w,face_t]);
    }
}
module button_fit_gauge(){
    intersection(){face_top(); translate([button_bore_x,button_upper_y,-.1]) cylinder(h=3,d=14);}
}
module assembly_caps_parked(h,battery=false){
    color([.20,.25,.31]) rear_bottom(h,battery);
    if(battery) battery_mock();
    board_mock(h);
    installed_top(h){
        for(yy=[button_lower_y,button_upper_y])
            color([.24,.78,.42])
                translate([button_bore_x,yy,button_seating_drop(2.30)]) game_button_local(sign(yy));
    }
}
module cap_socket_detail(){
    color([.15,.75,.45]) rotate([180,0,0]) game_button_print();
}
module tact_switch_test_post(){
    union(){
        rr(11,11,1.1,.8);
        translate([0,0,1.1]) rr(4.65,4.65,1.75,.25);
    }
}
module game_button_small_socket(){
    button_nest_side=4.90;
    button_nest_mouth=5.25;
    game_button_print();
}
module game_button_large_socket(){
    button_nest_side=5.45;
    button_nest_mouth=5.8;
    game_button_print();
}
module usb_web_strength_coupon(){
    intersection(){
        face_top();
        translate([-28.2,-12.0,-.1]) cube([15.4,24.0,face_t+1]);
    }
}
module locating_tab_coupon_top(){
    intersection(){
        face_top();
        translate([-7.0,11.50,-.1]) cube([10.0,4.2,face_t+lip_h+.4]);
    }
}
module locating_tab_coupon_base(){
    intersection(){
        rear_bottom(slim_h,false);
        translate([-7.0,-15.70,-.1]) cube([10.0,4.2,slim_h+.3]);
    }
}
module switch_height_post(hh=1.35) {
    union(){
        rr(12,12,1.5,1.0);
        translate([0,0,1.5]) rr(4.65,4.65,hh,.30);
        translate([0,0,1.5+hh]) cylinder(h=.45,d=2.30);
    }
}
module switch_height_two_test_posts() {
    translate([0,0,0]) switch_height_post(1.35);
    translate([17,0,0]) switch_height_post(1.80);
}
module tall_switch_assembly(h,hh=1.8,cap_press=0) {
    translate([button_x,-button_upper_y,h-board_below_lip+pcb_t]){
        color([.70,.74,.77]) rr(4.65,4.65,hh,.30);
        color([.90,.91,.92]) translate([0,0,hh]) cylinder(h=.45,d=2.3);
    }
    gap=button_seating_drop(hh);
    installed_top(h) translate([button_bore_x,button_upper_y,gap+cap_press])
        color([.26,.83,.39]) game_button_local();
}
module tall_switch_interference(hh,press=0) {
    h=slim_h;
    gap=button_seating_drop(hh);
    intersection(){
        translate([button_x,-button_upper_y,h-board_below_lip+pcb_t])
            rr(4.65,4.65,hh,.30);
        installed_top(h) translate([button_bore_x,button_upper_y,gap+press])
            game_button_local();
    }
}
module pcb_body_interference(hh,press=0) {
    h=slim_h;
    gap=button_seating_drop(hh);
    intersection(){
        translate([button_x,-button_upper_y,h-board_below_lip+pcb_t])
            rr(4.65,4.65,hh,.30);
        installed_top(h) translate([button_bore_x,button_upper_y,gap+press])
            game_button_local();
    }
}
module pcb_floor_interference(hh,press=0){
    h=slim_h;
    gap=button_seating_drop(hh);
    intersection(){
        translate([button_x,-button_upper_y,h-board_below_lip+pcb_t-.1])
           cube([7.1,7.1,.1],center=false);
        installed_top(h) translate([button_bore_x,button_upper_y,gap+press])
           game_button_local();
    }
}
module v143_board_bare(h) {
    translate([0,0,h-board_below_lip])
        linear_extrude(height=pcb_t) polygon(points=[
           [-pcb_l/2,-pcb_w/2+2],[-pcb_l/2+2,-pcb_w/2],
           [pcb_l/2,-pcb_w/2],[pcb_l/2,pcb_w/2],
           [-pcb_l/2+2,pcb_w/2],[-pcb_l/2,pcb_w/2-2]]);
}
module v143_reset_tact(h) {
    translate([reset_x,-13.35,h-board_below_lip+1.65])
        cube([2.0,1.50,2.0],center=true);
}
module v143_screen_glass(h) {
    translate([screen_x,0,h-board_below_lip+3.55])
        rr(31.0,17.7,.10,.40);
}
module v143_screen_mask_comparison() {
    translate([-46,0,0]) face_top();
    translate([46,0,0]) face_top();
}
module v143_reset_switch_contact(press=0) {
    intersection() {
       v143_reset_tact(slim_h);
       translate([0,press,0]) reset_button_local(slim_h);
    }
}
module v143_game_seated_press(press=0) {
    intersection(){
      installed_top(slim_h) face_top();
      installed_top(slim_h)
        translate([button_bore_x,button_upper_y,button_seating_drop(1.8)+press])
           game_button_local(1);
    }
}
if (part=="top") face_top();
else if (part=="button_offset_preview") button_offset_preview();
else if(part=="bottom_battery") rear_bottom(battery_h,true);
else if(part=="screen_bevel_coupon") screen_bevel_fit_coupon();
else if(part=="bottom_slim") rear_bottom(slim_h,false);
else if(part=="pcb_usb_end_fit_coupon") pcb_usb_end_fit_coupon();
else if(part=="game_button") game_button_print(1);
else if(part=="game_button_upper") game_button_print(-1);
else if(part=="game_button_lower") game_button_print(1);
else if(part=="reset_button") reset_button_print();
else if(part=="print_battery") print_plate(battery_h,true);
else if(part=="print_slim") print_plate(slim_h,false);
else if(part=="assembly_battery") assembly(battery_h,true);
else if(part=="assembly_slim") assembly(slim_h,false);
else if(part=="exploded_battery") assembly(battery_h,true,9);
else if(part=="battery_gauge") battery_size_gauge();
else if(part=="protected_battery_gauge") protected_battery_gauge();
else if(part=="button_gauge") button_fit_gauge();
else if(part=="usb_web_strength_coupon") usb_web_strength_coupon();
else if(part=="locating_tab_coupon_top") locating_tab_coupon_top();
else if(part=="locating_tab_coupon_base") locating_tab_coupon_base();
else if(part=="switch_test_post") tact_switch_test_post();
else if(part=="caps_parked_battery") assembly_caps_parked(battery_h,true);
else if(part=="caps_parked_slim") assembly_caps_parked(slim_h,false);
else if(part=="cap_socket_detail") cap_socket_detail();
else if(part=="button_small_socket") game_button_small_socket();
else if(part=="button_large_socket") game_button_large_socket();
else if(part=="reset_gauge") reset_fit_gauge();
else if(part=="usb_9p5_gauge") usb_9p5_gauge();
else if(part=="screw_corner_gauge") screw_corner_fit_gauge();
else if(part=="interference_top_bottom") intersection(){rear_bottom(battery_h,true);installed_top(battery_h)face_top();}
else if(part=="interference_top_slim") intersection(){rear_bottom(slim_h,false);installed_top(slim_h)face_top();}
else if(part=="interference_cell") intersection(){rear_bottom(battery_h,true);protected_battery_mock();}
else if(part=="interference_corner_screws") intersection(){
    rear_bottom(slim_h,false);installed_top(slim_h)face_top();
}
else if(part=="interference_board") intersection(){rear_bottom(battery_h,true);board_mock(battery_h);}
else if(part=="interference_reset") intersection(){rear_bottom(slim_h,false);board_mock(slim_h);}
else if(part=="interference_reset_board") intersection(){board_mock(slim_h);rear_bottom(slim_h,false);}
else if(part=="interference_usb_board") intersection(){board_mock(slim_h);rear_bottom(slim_h,false);}
else if(part=="usb_slide_fit_coupon") usb_slide_fit_coupon();
else if(part=="usb_port_fit_gauge") usb_port_fit_gauge();
else if(part=="usb_roof_section") usb_roof_section();
else if(part=="reset_preview") {rear_bottom(slim_h,false);board_mock(slim_h);color([.9,.25,.2])reset_button_local(slim_h);}
else if(part=="interference_reset_board") intersection(){board_mock(slim_h);rear_bottom(slim_h,false);}
else if(part=="interference_reset_top") intersection(){installed_top(slim_h)face_top();rear_bottom(slim_h,false);}
else if(part=="interference_usb") intersection(){
    board_mock(slim_h);
    union(){rear_bottom(slim_h,false);installed_top(slim_h)face_top();}
}
else if(part=="interference_reset_actuation") intersection(){
    board_mock(slim_h);translate([0,.30,0]) reset_button_local(slim_h);
}
else if(part=="interference_reset_pusher_base") intersection(){
    rear_bottom(slim_h,false);reset_button_local(slim_h);
}
else if(part=="interference_reset_pusher_board") intersection(){
    board_mock(slim_h);reset_button_local(slim_h);
}
else if(part=="interference_reset_pusher_top") intersection(){
    installed_top(slim_h)face_top();reset_button_local(slim_h);
}
else if(part=="interference_reset_pressed_board") intersection(){
    board_mock(slim_h);translate([0,.35,0])reset_button_local(slim_h);
}
else if(part=="reset_print_test") reset_button_print();
else if(part=="v143_mask_test") screen_bevel_fit_coupon();
else if(part=="v143_screen_glass_interference") intersection(){v143_screen_glass(slim_h);installed_top(slim_h) face_top();}
else if(part=="v143_reset_pcb_interference") intersection(){v143_board_bare(slim_h);reset_button_local(slim_h);}
else if(part=="v143_reset_pcb_pressed_interference") intersection(){v143_board_bare(slim_h);translate([0,.35,0])reset_button_local(slim_h);}
else if(part=="v143_reset_tact_at_rest") v143_reset_switch_contact(0);
else if(part=="v143_reset_tact_pressed") v143_reset_switch_contact(.35);
else if(part=="v143_game_guided_interference") v143_game_seated_press(0);
else if(part=="v143_game_guided_pressed_interference") v143_game_seated_press(.35);
else if(part=="usb_port_section_coupon") usb_port_section_coupon();
else if(part=="reset_slot_section_coupon") reset_slot_section_coupon();
else if(part=="interference_game_pressed") intersection(){
    board_mock(slim_h);
    installed_top(slim_h)
        translate([button_bore_x,button_upper_y,.35]) game_button_local();
}
else if(part=="usb_fit_coupon") {
    intersection(){rear_bottom(slim_h,false);
        translate([-30,-7.6,-.05]) cube([12,15.2,slim_h+1]);}
}
else if(part=="interference_game_board") intersection(){board_mock(slim_h);installed_top(slim_h)translate([button_bore_x,button_upper_y,0])game_button_local();}
else if(part=="interference_screen") intersection(){board_mock(slim_h);installed_top(slim_h)face_top();}
else if(part=="switch_heights_1p35_1p80") switch_height_two_test_posts();
else if(part=="switch_height_1p35") switch_height_post(1.35);
else if(part=="switch_height_1p80") switch_height_post(1.80);
else if(part=="switch_housing_1p35_rest") tall_switch_interference(1.35,0);
else if(part=="switch_housing_1p80_rest") tall_switch_interference(1.80,0);
else if(part=="switch_housing_1p35_press") tall_switch_interference(1.35,.35);
else if(part=="switch_housing_1p80_press") tall_switch_interference(1.80,.35);
else if(part=="assembly_switch_1p35") {rear_bottom(slim_h,false); tall_switch_assembly(slim_h,1.35,0);}
else if(part=="assembly_switch_1p80") {rear_bottom(slim_h,false); tall_switch_assembly(slim_h,1.8,0);}
else if(part=="interference_game") intersection(){face_top();translate([button_bore_x,button_upper_y,0])game_button_local(1);}
else if(part=="interference_game_lower") intersection(){face_top();translate([button_bore_x,button_lower_y,0])game_button_local(-1);}
else if(part=="test_switch_housing_1p0") intersection(){
  installed_top(slim_h)translate([button_bore_x,button_upper_y,0])game_button_local();
  translate([button_x,-button_upper_y,slim_h-board_below_lip+pcb_t]) rr(4.65,4.65,1.0,.25);
}
else if(part=="test_switch_housing_1p2") intersection(){
  installed_top(slim_h)translate([button_bore_x,button_upper_y,0])game_button_local();
  translate([button_x,-button_upper_y,slim_h-board_below_lip+pcb_t]) rr(4.65,4.65,1.2,.25);
}
else if(part=="test_switch_housing_1p5") intersection(){
  installed_top(slim_h)translate([button_bore_x,button_upper_y,0])game_button_local();
  translate([button_x,-button_upper_y,slim_h-board_below_lip+pcb_t]) rr(4.65,4.65,1.5,.25);
}
else if(part=="test_switch_housing_1p8") intersection(){
  installed_top(slim_h)translate([button_bore_x,button_upper_y,0])game_button_local();
  translate([button_x,-button_upper_y,slim_h-board_below_lip+pcb_t]) rr(4.65,4.65,1.8,.25);
}
else if(part=="interference_game_parked_top") intersection(){
    installed_top(slim_h) face_top();
    installed_top(slim_h)
      translate([button_bore_x,button_upper_y,button_seating_drop(2.30)]) game_button_local(1);
}
else if(part=="interference_game_parked_top_lower") intersection(){
    installed_top(slim_h) face_top();
    installed_top(slim_h)
      translate([button_bore_x,button_lower_y,button_seating_drop(2.30)]) game_button_local(-1);
}
else if(part=="interference_game_pressed_top") intersection(){
    installed_top(slim_h) face_top();
    installed_top(slim_h)
      translate([button_bore_x,button_upper_y,button_seating_drop(2.30)+.35]) game_button_local(1);
}
else if(part=="interference_game_pressed_top_lower") intersection(){
    installed_top(slim_h) face_top();
    installed_top(slim_h)
      translate([button_bore_x,button_lower_y,button_seating_drop(2.30)+.35]) game_button_local(-1);
}
else if(part=="actual_2p3_switch_rest") tall_switch_interference(2.30,0);
else if(part=="actual_2p3_switch_press") tall_switch_interference(2.30,.35);
else if(part=="interference_reset_pressed_base") intersection(){
  rear_bottom(slim_h,false); translate([0,.35,0])reset_button_local(slim_h);
}
else if(part=="interference_reset_pressed_top") intersection(){
  installed_top(slim_h)face_top();translate([0,.35,0])reset_button_local(slim_h);
}
else assembly(battery_h,true);
