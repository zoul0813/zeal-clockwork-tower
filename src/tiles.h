/* Where each picture starts in assets/tileset.gif, 16 tiles to a row.
 * Tall sprites use two neighbouring tiles. */
#ifndef TILES_H
#define TILES_H

#define TILE_EMPTY           0U
#define TILE_STONE           1U
#define TILE_STONE_BLOCK     16U
#define TILE_STONE_ALT       17U
#define TILE_PLANK_L         19U
#define TILE_PLANK_M         20U
#define TILE_PLANK_R         21U
#define TILE_GIRDER_L        22U
#define TILE_GIRDER_M        23U
#define TILE_GIRDER_R        24U
#define TILE_LADDER_TOP      25U
#define TILE_LADDER          41U
#define TILE_SPIKES          26U
#define TILE_VENT            27U
#define TILE_CRATE           32U
#define TILE_PIPE_H          33U
#define TILE_PIPE_V          34U
#define TILE_PIPE_DR         35U
#define TILE_PIPE_DL         36U
#define TILE_CHAIN           37U
#define TILE_LANTERN         38U
#define TILE_BANNER          39U
#define TILE_DOOR_SHUT       28U
#define TILE_DOOR_OPEN       30U
#define TILE_BG_WALL         48U
#define TILE_BG_PILLAR       52U
#define TILE_BG_CAPITAL      53U
#define TILE_BG_BEAM         54U
#define TILE_BG_GEAR         64U
#define TILE_BG_ROSE         69U
#define TILE_BG_COG          74U
#define TILE_BG_WINDOW       77U
#define SPR_IDLE1            144U
#define SPR_IDLE2            146U
#define SPR_RUN1             148U
#define SPR_RUN2             150U
#define SPR_RUN3             152U
#define SPR_RUN4             154U
#define SPR_RUN5             156U
#define SPR_RUN6             158U
#define SPR_JUMP             160U
#define SPR_FALL             162U
#define SPR_CLIMB1           164U
#define SPR_CLIMB2           166U
#define SPR_OFF              168U
#define SPR_STEAM            170U
#define SPR_STEAM2           172U
#define SPR_PUFF1            174U
#define SPR_PUFF2            175U
#define SPR_GEAR1            176U
#define SPR_GEAR2            177U
#define SPR_GEAR3            178U
#define SPR_GEAR4            179U
#define SPR_KEY1             180U
#define SPR_KEY2             181U
#define SPR_KEY3             182U
#define SPR_BEETLE1          183U
#define SPR_BEETLE2          184U
#define SPR_BEETLE3          185U
#define SPR_LIFT             186U
#define SPR_SPARK1           187U
#define SPR_SPARK2           188U
#define SPR_SPARK3           189U
#define SPR_GAUGE            192U
#define TILE_MARK_START      122U
#define TILE_MARK_GEAR       123U
#define TILE_MARK_KEY        124U
#define TILE_MARK_BEETLE     125U
#define TILE_MARK_LIFT_H     126U
#define TILE_MARK_LIFT_V     127U

#define FONT_FIRST           208U  /* 0-9 A-Z / : ! . - ' ? space */
#define FONT_SPACE           251U
#define GEAR_COLORS          192U  /* palette slots that turn the background gears */
#define GEAR_SHADES          64

#endif
