"""T-states spent between stages of a frame. usage: profile.py floor"""
import sys; from bot import *
n=int(sys.argv[1]); b=Bot(); b.start(); b.state()
if n>1:
    b.cmd(f"wb 0x{b.sym['_floor_no']:x} {n-1}"); b.cmd(f"wb 0x{b.sym['_spring']:x} 1")
    for _ in range(500):
        b.keys(); b.sync(); Game.state(b)
        if b.out==0 and b.spring>230: break
marks=['_read_input','_player_update','_actors_update','_level_at_door','_camera_follow_target','_end_frame','_physics_entities_sync','_hud_update','_gfx_wait_vblank','_sprites_render','_level_turn_gears','_gfx_wait_end_vblank','_audio_tick']
tot=dict.fromkeys(marks,0); N=60; b.run(130); b.keys('RIGHT'); b.sync(); t=b.cmd('info') and None
prev=None
for _ in range(N):
    for i,m in enumerate(marks[1:]+marks[:1]):
        r=b.cmd(f"until 0x{b.sym[m]:x} 3000000")['tstates']
        if prev is not None: tot[marks[i]]+=r-prev
        prev=r
print(n,{k[1:]:v//N for k,v in tot.items()}); b.close()
