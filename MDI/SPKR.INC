;лллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллл
;лл                                                                        лл
;лл SPKR.INC                                                               лл
;лл                                                                        лл
;лл IBM Audio Interface Library -- XMIDI interpreter for IBM PC 1-voice    лл
;лл                                and Tandy 3-voice internal speakers     лл
;лл                                                                        лл
;лл Version 1.00 of 10-Nov-91: Initial version for AIL V2.0 release        лл
;лл         1.01 of 29-Feb-92: Linear pitch/modulation options added       лл
;лл                            PC speaker clicks reduced                   лл
;лл         1.02 of 21-Apr-92: Tandy modulation bug fixed                  лл
;лл CMS     rev 6.5, MDI build (see CHANGELOG_AIL2_CMS.TXT)                лл
;лл                                                                        лл
;лл 8086 ASM source compatible with Turbo Assembler v2.0 or later          лл
;лл Author: John Miles                                                     лл
;лл                                                                        лл
;лллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллл
;лл                                                                        лл
;лл Copyright (C) 1991, 1992 Miles Design, Inc.                            лл
;лл                                                                        лл
;лл Miles Design, Inc.                                                     лл
;лл 10926 Jollyville #308                                                  лл
;лл Austin, TX 78759                                                       лл
;лл (512) 345-2642 / FAX (512) 338-9630 / BBS (512) 454-9990               лл
;лл                                                                        лл
;лллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллллл
                ;
                ;Driver-specific configuration equates
                ;

                IFDEF IBMPC
MAX_REC_CHAN    equ 2                   ;Max channel recognized by synths
MAX_TRUE_CHAN   equ 2                   ;Max channel available for locking
NUM_VOICES      equ 1                   ;# of physical voices available
NUM_SLOTS       equ 2                   ;# of virtual voices available
                ELSEIFDEF TANDY
MAX_REC_CHAN    equ 4 
MAX_TRUE_CHAN   equ 4
NUM_VOICES      equ 3
NUM_SLOTS       equ 4
ELSEIFDEF CMS
MAX_REC_CHAN    equ 13
MAX_TRUE_CHAN   equ 13
NUM_VOICES      equ 12
NUM_SLOTS       equ 24                  ;CMS rev 5.0: 24 = 12 chorus pairs
;soundPortequ 0220h

ENDIF

                IFDEF CMS
                                        ;MDI build: the AIL 3 sequencer uses
                                        ;channel 1 for music (GM channelization),
                                        ;set both to 2 to ignore channel 1 as the
                                        ;.ADV driver does
MIN_TRUE_CHAN   equ 1                   ;Min channel # (1-based)
MIN_REC_CHAN    equ MIN_TRUE_CHAN       ;name used by MDIAIL2X.ASM
                ELSE
MIN_TRUE_CHAN   equ 2                   ;Min channel # (1-based)
                ENDIF

DEF_SYNTH_VOL   equ 100                 ;Init vol=100%
DEF_TC_SIZE     equ 0                   ;No timbres used
MAX_TIMBS       equ 0                  

VEL_SENS        equ 1                   ;Velocity sensitivity disabled if 0

VEL_TRUE        equ 1                   ;Full velocity sensitivity range if 1
                                        ;(set to 0 to reduce playback noise)
DEF_PITCH_RANGE equ 12                  ;Default pitch wheel range (semitones)

LINEAR_PITCH    equ 1                   ;0 for semitonal pitch wheel response

EMULATE_MOD     equ 0                   ;(Active only w/LINEAR_PITCH = 1)
MOD_RATE        equ 20                  ; FM simulated at 20 Hz
MOD_DEPTH       equ 5                   ; 5 pitch wheel units/modulation unit

DEBUG_NOTES     equ 0                   ;1 = print marker characters (INT 29h):
                                        ;  #  note dropped, no free slot
                                        ;  +  voice taken from another slot
                                        ;  !  XMIDI note queue overflow
                                        ;     (needs the edit in XMIDI.ASM)
DBG             MACRO dchar
                IF DEBUG_NOTES
                push ax
                mov al,dchar
                int 29h
                pop ax
                ENDIF
                ENDM
CMS_ATTACK      equ 1                   ;1 = attack ramp of slow programs
CMS_AUTOVIB     equ 1                   ;1 = automatic vibrato of programs
CMS_VIB_DELAY   equ 23                  ;ticks before vibrato starts (191 ms)
CMS_VIB_RAMP    equ 35                  ;fade-in of the vibrato (292 ms)
CMS_VIB_RATE    equ 12                  ;phase step per tick of 256 (5.6 Hz)
CMS_VIB_STEPS   equ 8                   ;depth at full CC1: +-8/16 semitone
CMS_GAIN        equ 1                   ;1 = velocity scaled by the program's gain
CMS_PAN_SWAP    equ 0                   ;1 = swap left/right if CC10 pans the
                                        ;wrong way round
CMS_CHORUS      equ 1                   ;1 = chorus pairs for programs with detune
CMS_CHORUS_MINFREE equ 4                ;free voices needed for a pair
CMS_CHORUS_SPREAD  equ 40               ;pair pan: first -40, second +40
CMS_PAIR_LEVEL  equ 112                 ;level of the first voice, of 127
CMS_DRUMS       equ 1                   ;1 = GM drums on channel 10 (notes 35-59),
                                        ;0 = channel 10 plays like the others
CMS_PROGRAMS    equ 1                   ;1 = decay/sustain level/release length per
                                        ;GM program, 0 = no decay, fixed release
CMS_RELEASE     equ 1                   ;1 = release ramp, 0 = cut at once
CMS_AMP_ONLY    equ 1                   ;1 = CC7/CC11/envelope write amplitude
                                        ;only, 0 = rewrite the whole voice
                IFDEF CMS
KEY_BASE        equ 33                  ;rev 6.1: table index = key - KEY_BASE + 12
                                        ;(the normalisation below adds one octave),
                                        ;so A0 (MIDI 21) = index 0 needs 33.
                                        ;Measured with 24: every note +900 cents
CMS_BEND_RANGE  equ 2                   ;pitch wheel range in semitones (GM default;
                                        ;the shell ignores RPN/PATCH_BENDER)
CMS_REL_TICKS   equ 8                   ;release length, ticks of 1/QUANT_RATE
                                        ;(8 ticks = 67 ms at 120 Hz)
                ELSE
KEY_BASE        equ 24
                ENDIF

                ;
                ;Driver Description Table (DDT)
                ;Returned by describe_driver() proc
                ;
                ;MDI build: DDT renamed DDT_2X, service_rate and default_IRQ
                ;removed/renamed as required by MDIAIL2X.ASM (the shell requests
                ;the QUANT_RATE service itself)

DDT_2X          LABEL WORD
min_API_version dw 200                  ;Minimum API version required = 2.00
drvr_type       dw 3                    ;Type 3: XMIDI emulation
data_suffix     db 4 dup (0)            ;No Global Timbre Library used
device_name_o   dw OFFSET devnames      ;Pointer to list of supported devices
device_name_s   dw ?
IFDEF CMS
default_IO      dw 0220h                ;Factory default I/O CMS port
ELSE
default_IO      dw -1                   ;Factory default I/O parameters
ENDIF
default_INTR    dw -1
default_DMA     dw -1
default_DRQ     dw -1
display_size    dw 0                    ;No display

devnames        LABEL BYTE
                IFDEF IBMPC
                db 'IBM PC or compatible internal speaker',0
                ELSEIFDEF TANDY
                db 'Tandy 3-voice internal sound',0
ELSEIFDEF CMS
db 'Creative Music System (CMS) / Game Blaster',0
                ENDIF
                db 0                    ;0 to end list of device names

                ;
                ;Default setup values & internal constants
                ;

                IFDEF IBMPC

value_l         db 136,181,78,64,65,205,196,61,67,124,42,214
                db 136,181,255,209,32,167,226,30,206,190,242,138
                db 68,65,127,232,144,99,99,143,231,95,1,189
                db 162,160,191,244,72,177,49,199,112,47,254,224
                db 209,208,222,251,36,88,152,227,57,151,255,111
                db 232,104,239,125,17,172,76,241,156,75,255,183
                db 116,52,247,190,136,86,38,248,206,165,127,91
                db 58,26,251,223,196,171,147,124,103,82,63,45

value_h         db 142,134,253,240,226,213,201,190,179,169,160,150
                db 142,134,126,119,113,106,100,95,89,84,79,75
                db 71,67,63,59,56,53,50,47,44,42,40,37
                db 35,33,31,29,28,26,25,23,22,21,19,18
                db 17,16,15,14,14,13,12,11,11,10,9,9
                db 8,8,7,7,7,6,6,5,5,5,4,4
                db 4,4,3,3,3,3,3,2,2,2,2,2
                db 2,2,1,1,1,1,1,1,1,1,1,1

                ELSEIFDEF TANDY

value_l         db 7,7,9,14,6,0,12,10,10,8,0,9
                db 7,7,9,14,6,0,12,10,10,8,0,9
                db 7,7,9,14,6,0,12,10,10,8,0,9
                db 7,7,9,14,6,0,12,10,10,12,15,5
                db 11,3,12,7,3,0,14,13,13,14,15,2
                db 5,9,14,3,9,0,7,14,6,15,7,1
                db 10,4,15,9,4,0,11,7,3,15,11,8
                db 5,2,15,12,10,8,5,3,1,15,13,12

value_h         db 53,50,47,44,42,40,37,35,33,63,60,56
                db 53,50,47,44,42,40,37,35,33,63,60,56
                db 53,50,47,44,42,40,37,35,33,63,60,56
                db 53,50,47,44,42,40,37,35,33,31,29,28
                db 26,25,23,22,21,20,18,17,16,15,14,14
                db 13,12,11,11,10,10,9,8,8,7,7,7
                db 6,6,5,5,5,5,4,4,4,3,3,3
                db 3,3,2,2,2,2,2,2,2,1,1,1

atten           db 15,14,14,14,14,14,14,14,13,13,13,13,13,13,13,13
                db 12,12,12,12,12,12,12,12,11,11,11,11,11,11,11,11
                db 10,10,10,10,10,10,10,10,9,9,9,9,9,9,9,9
                db 8,8,8,8,8,8,8,8,7,7,7,7,7,7,7,7
                db 6,6,6,6,6,6,6,6,5,5,5,5,5,5,5,5
                db 4,4,4,4,4,4,4,4,3,3,3,3,3,3,3,3
                db 2,2,2,2,2,2,2,2,1,1,1,1,1,1,1,1
                db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0

atten_reg       db 090h,0b0h,0d0h
part_reg        db 080h,0a0h,0c0h

ELSEIFDEF CMS

; Logic channel - first chip/second chip
ChanReg         db 000,001,002,003,004,005,000,001,002,003,004,005

; Set octave command
OctavReg        db 10h,10h,11h,11h,12h,12h,10h,10h,11h,11h,12h,12h

; Freq
value_l         db 003,031,058,083,107,130,151,172,191,209,226,242
                db 003,031,058,083,107,130,151,172,191,209,226,242
                db 003,031,058,083,107,130,151,172,191,209,226,242
                db 003,031,058,083,107,130,151,172,191,209,226,242
                db 003,031,058,083,107,130,151,172,191,209,226,242
                db 003,031,058,083,107,130,151,172,191,209,226,242
                db 003,031,058,083,107,130,151,172,191,209,226,242
                db 003,031,058,083,107,130,151,172,191,209,226,242

; Octave
value_h         db 000,000,000,000,000,000,000,000,000,000,000,000
                db 001,001,001,001,001,001,001,001,001,001,001,001
                db 002,002,002,002,002,002,002,002,002,002,002,002
                db 003,003,003,003,003,003,003,003,003,003,003,003
                db 004,004,004,004,004,004,004,004,004,004,004,004
                db 005,005,005,005,005,005,005,005,005,005,005,005
                db 006,006,006,006,006,006,006,006,006,006,006,006
                db 007,007,007,007,007,007,007,007,007,007,007,007

; Frequency register N for octave 0 in 1/16 semitone steps from A0 (27.5 Hz),
; same table as SoftMPU pitchN[]: octave = p/192, N = pitchN[p mod 192]
pitchN          db 3,4,6,8,10,12,13,15,17,19,21,22,24,26,28,29
                db 31,33,35,36,38,40,41,43,45,46,48,50,51,53,55,56
                db 58,60,61,63,65,66,68,69,71,72,74,76,77,79,80,82
                db 83,85,87,88,90,91,93,94,96,97,99,100,102,103,105,106
                db 107,109,110,112,113,115,116,118,119,120,122,123,125,126,127,129
                db 130,131,133,134,136,137,138,140,141,142,144,145,146,148,149,150
                db 151,153,154,155,157,158,159,160,162,163,164,165,167,168,169,170
                db 172,173,174,175,177,178,179,180,181,182,184,185,186,187,188,190
                db 191,192,193,194,195,196,198,199,200,201,202,203,204,205,206,208
                db 209,210,211,212,213,214,215,216,217,218,219,220,221,223,224,225
                db 226,227,228,229,230,231,232,233,234,235,236,237,238,239,240,241
                db 242,243,244,245,246,246,247,248,249,250,251,252,253,254,255,255

; Per-program envelope data, index = GM program 0-127. Built from SoftMPU
; cmsDecayFor()/cmsTimbreFor(); tick lengths converted from 9.77 ms (SoftMPU)
; to 8.33 ms (QUANT_RATE 120): x1.171875, nonzero values at least 1.
; decay length in ticks (0 = sustained)
prog_decay      db 223,223,223,223,223,223,223,223,223,223,223,223,223,223,223,223
                db 0,0,0,0,0,0,0,0,59,59,59,59,59,35,35,59
                db 70,70,70,70,70,70,70,70,0,0,0,0,0,76,47,47
                db 0,0,0,0,0,0,0,35,0,0,0,0,0,0,0,0
                db 0,0,0,0,0,0,0,0,0,47,0,0,0,0,0,0
                db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
                db 70,70,70,70,70,70,70,70,59,59,59,59,59,59,59,59
                db 29,29,29,29,29,29,29,29,29,0,0,29,29,0,0,29

; level the decay ends at, 0-127
prog_sus        db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
                db 0,0,0,0,0,0,0,0,32,32,32,32,0,71,71,0
                db 65,65,65,65,0,0,4,4,0,0,0,0,0,0,0,0
                db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
                db 0,0,0,0,0,0,0,0,0,56,0,0,0,0,0,0
                db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
                db 0,0,0,0,0,0,0,0,66,0,0,0,0,0,0,0
                db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0

; release length in ticks
prog_rel        db 29,29,29,29,29,29,29,29,41,41,41,41,41,41,41,41
                db 6,6,6,15,15,2,2,2,11,11,11,11,11,2,2,11
                db 2,2,2,2,6,6,6,6,6,6,8,8,8,8,8,8
                db 32,32,32,32,43,43,43,32,6,6,6,6,6,6,6,6
                db 6,6,6,6,6,6,6,6,2,2,2,2,2,2,2,2
                db 7,7,7,7,7,7,7,7,47,47,47,47,47,47,47,47
                db 12,12,12,12,12,12,12,12,7,7,7,7,7,7,7,7
                db 5,5,5,5,5,5,5,5,9,9,9,9,9,9,9,9

; attack length in ticks (0 = none), x1.171875 as above
prog_att        db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
                db 1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0
                db 0,0,0,0,0,0,0,0,2,2,2,2,2,0,0,0
                db 14,14,14,14,2,2,2,0,1,1,1,1,1,1,1,1
                db 2,2,2,2,2,2,2,2,8,8,8,8,8,8,8,8
                db 1,1,1,1,1,1,1,1,4,4,4,4,4,4,4,4
                db 7,7,7,7,7,7,7,7,0,0,0,0,0,0,0,0
                db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0

; automatic vibrato depth 0-127
prog_vib        db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
                db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
                db 0,0,0,0,0,0,0,0,17,17,19,12,0,0,0,0
                db 64,64,64,64,22,22,22,0,25,12,12,12,12,10,12,12
                db 6,6,6,6,0,6,6,6,24,24,24,24,24,24,24,24
                db 0,8,8,8,8,8,8,8,0,64,0,0,0,0,0,0
                db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
                db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0

; vibrato sine, -64..64, 64 steps per period
vibWave         db 0,6,12,19,24,30,36,41,45,49,53,56,59,61,63,64
                db 64,64,63,61,59,56,53,49,45,41,36,30,24,19,12,6
                db 0,-6,-12,-19,-24,-30,-36,-41,-45,-49,-53,-56,-59,-61,-63,-64
                db -64,-64,-63,-61,-59,-56,-53,-49,-45,-41,-36,-30,-24,-19,-12,-6

; velocity scale of the program, of 127
prog_gain       db 80,80,80,80,80,80,80,80,80,80,80,80,80,80,80,80
                db 71,71,71,100,100,72,72,72,127,127,127,127,127,127,127,127
                db 127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,127
                db 127,127,127,127,104,104,104,127,37,50,50,50,50,67,50,50
                db 81,81,81,81,81,81,81,81,79,127,79,79,79,79,79,79
                db 60,127,60,60,60,60,60,60,127,127,127,127,127,127,127,127
                db 127,127,127,127,127,127,127,127,94,127,127,127,127,127,127,127
                db 127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,127

; chorus detune of the second voice, 1/16 semitone (0 = no chorus)
prog_det        db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
                db 0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,0
                db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
                db 2,2,2,2,3,3,3,0,0,0,0,0,0,0,0,0
                db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
                db 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2
                db 1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0
                db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0

; level of the second voice, of 127
prog_cs         db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
                db 0,0,0,41,41,51,51,51,0,0,0,0,0,0,0,0
                db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
                db 64,64,64,64,102,102,102,64,0,0,0,0,0,0,0,0
                db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
                db 102,102,102,102,102,102,102,102,84,127,108,108,108,108,108,108
                db 127,127,127,127,127,127,127,127,0,0,0,0,0,0,0,0
                db 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0

; Drum table, GM notes 35-59, 8 words per drum, from SoftMPU drumDefs[]:
; noise param, noise decay, noise level, tone key, tone sweep (semitones),
; tone sweep step (1/16 semitone per tick), tone decay, tone level.
; Decays x1.171875 and steps x0.853125 for the 8.33 ms tick (SoftMPU 9.77 ms).
drum_tab        dw 0,0,0,32,4,14,9,127   ;35
                dw 0,0,0,34,6,20,13,100   ;36
                dw 0,2,38,100,0,0,4,42   ;37
                dw 2,19,100,55,6,20,6,110   ;38
                dw 1,12,127,0,0,0,0,0   ;39
                dw 2,12,80,59,6,20,5,80   ;40
                dw 0,0,0,41,4,14,59,67   ;41
                dw 0,8,52,0,0,0,0,0   ;42
                dw 0,0,0,43,4,14,61,71   ;43
                dw 0,12,38,0,0,0,0,0   ;44
                dw 0,0,0,45,4,14,56,67   ;45
                dw 0,50,50,0,0,0,0,0   ;46
                dw 0,0,0,47,4,14,53,71   ;47
                dw 0,0,0,50,4,14,46,70   ;48
                dw 0,138,67,0,0,0,0,0   ;49
                dw 0,0,0,51,4,14,43,71   ;50
                dw 0,176,8,90,0,0,7,45   ;51
                dw 0,91,57,0,0,0,0,0   ;52
                dw 0,223,8,88,0,0,12,16   ;53
                dw 0,13,72,0,0,0,0,0   ;54
                dw 0,135,62,0,0,0,0,0   ;55
                dw 0,0,0,69,0,0,6,54   ;56
                dw 0,163,49,0,0,0,0,0   ;57
                dw 0,61,19,100,0,0,2,90   ;58
                dw 0,176,8,90,0,0,7,45   ;59

; Volume
atten           db 0,1,1,1,1,1,1,1,2,2,2,2,2,2,2,2
                db 3,3,3,3,3,3,3,3,4,4,4,4,4,4,4,4
                db 5,5,5,5,5,5,5,5,6,6,6,6,6,6,6,6
                db 7,7,7,7,7,7,7,7,8,8,8,8,8,8,8,8
                db 9,9,9,9,9,9,9,9,10,10,10,10,10,10,10,10
                db 11,11,11,11,11,11,11,11,12,12,12,12,12,12,12,12
                db 13,13,13,13,13,13,13,13,14,14,14,14,14,14,14,14
                db 15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15


                ENDIF

vel_graph       db 82,85,88,91,94,97,100,103,106,109,112,115,118,121,124,127

                ;
                ;Misc. data
                ;

S_status        db NUM_SLOTS dup (?)  ;1=key on, 2=key off, 0=slot free
S_voice         db NUM_SLOTS dup (?)  ;Voice # or -1 assigned to slot
S_channel       db NUM_SLOTS dup (?)  ;MIDI channel owning slot
S_note          db NUM_SLOTS dup (?)  ;MIDI note # for slot's voice
S_keynum        db NUM_SLOTS dup (?)  ;MIDI key # before RBS translation
S_transpose     db NUM_SLOTS dup (?)  ;MIDI note transposition for slot
S_velocity      db NUM_SLOTS dup (?)  ;keyon velocity for note
S_sustain       db NUM_SLOTS dup (?)  ;note sustained if nonzero
S_update        db NUM_SLOTS dup (?)  ;bit mask for register updates

S_BLOCK         db NUM_SLOTS dup (?)  ;KON/BLOCK values
S_atten         db NUM_SLOTS dup (?)  ;Tandy attenuation register setup

S_env           db NUM_SLOTS dup (?)  ;CMS rev 1.0: envelope level 0-127
S_rel_env       db NUM_SLOTS dup (?)  ;CMS rev 1.0: level when release began
S_rel_remain    db NUM_SLOTS dup (?)  ;CMS rev 1.0: release ticks left
S_rel_total     db NUM_SLOTS dup (?)  ;CMS rev 2.0: release length in ticks
S_dec_total     db NUM_SLOTS dup (?)  ;CMS rev 2.0: decay length (0 = none)
S_dec_remain    db NUM_SLOTS dup (?)  ;CMS rev 2.0: decay ticks left
S_sus           db NUM_SLOTS dup (?)  ;CMS rev 2.0: level the decay ends at
S_attenR        db NUM_SLOTS dup (?)  ;CMS rev 4.0: right amplitude (S_atten = left)
S_drum          db NUM_SLOTS dup (?)  ;CMS rev 6.0: 0 note, 1 tone drum, 2 noise drum
S_nparam        db NUM_SLOTS dup (?)  ;CMS rev 6.0: noise generator rate 0-2
S_sweep         db NUM_SLOTS dup (?)  ;CMS rev 6.0: tone drum pitch fall per tick
S_vpan          db NUM_SLOTS dup (?)  ;CMS rev 5.0: pan offset of a chorus voice
S_det           db NUM_SLOTS dup (?)  ;CMS rev 5.0: detune in 1/16 semitone
S_age           db NUM_SLOTS dup (?)  ;CMS rev 3.0: ticks since note start (max 255)
S_att           db NUM_SLOTS dup (?)  ;CMS rev 3.0: attack length in ticks
S_vib_auto      db NUM_SLOTS dup (?)  ;CMS rev 3.0: automatic vibrato depth
S_vib           db NUM_SLOTS dup (?)  ;CMS rev 3.0: vibrato now, 1/16 semitone

S_p_val         dw NUM_SLOTS dup (?)
S_mod_value     dw NUM_SLOTS dup (?)  ;instantaneous pitch  for mod emulation

FREE            equ 0                 ;S_status[] phase equates
KEYON           equ 1
KEYOFF          equ 2

U_ALL_REGS      equ 01000001b         ;Bit mask equates for S_update
U_KSLTL         equ 01000000b
U_ADSR          equ 00100000b
U_FREQ          equ 00000001b
U_PITCH         equ 00000010b         ;CMS rev 3.0: frequency only (with U_FREQ)

MIDI_vol        db NUM_CHANS dup (?)  ;volume 
MIDI_pitch_l    db NUM_CHANS dup (?)  ;pitchwheel LSB
MIDI_pitch_h    db NUM_CHANS dup (?)  ;pitchwheel MSB
MIDI_express    db NUM_CHANS dup (?)  ;expression 
MIDI_sus        db NUM_CHANS dup (?)  ;HOLD1 pedal 
MIDI_mod        db NUM_CHANS dup (?)  ;modulation
MIDI_vprot      db NUM_CHANS dup (?)  ;voice protection

MIDI_voices     db NUM_CHANS dup (?)  ;# of voices assigned to channel
MIDI_prog       db NUM_CHANS dup (?)  ;CMS rev 2.0: GM program per channel
MIDI_vphase     db NUM_CHANS dup (?)  ;CMS rev 3.0: vibrato phase per channel
MIDI_pan        db NUM_CHANS dup (?)  ;CMS rev 4.0: CC10 pan, 64 = centre

V_channel       db NUM_VOICES dup (?) ;voice assigned to MIDI channel n or -1

S_V_priority    dw NUM_SLOTS dup (?)  ;adjusted voice priorities

MOD_accum       dw ?                  ;DDA accumulator for modulation timing
MOD_sign        dw ?                  ;sign (+/-) for modulation

last_val_l      db ?
last_val_h      db ?

IFDEF CMS
CmsOctaveStore  db 6 dup (0)
CmsLastFreq     db 12 dup (0)         ;CMS rev 6.3: frequency register per voice
ChanEnableReg   db 2 dup (0)
NoiseParamReg   db 2 dup (0)          ;CMS rev 6.0: register 16h copy
NoiseEnableReg  db 2 dup (0)          ;CMS rev 6.0: register 15h copy
ENDIF

                INCLUDE cms.inc         ;define driver procedure call numbers

;****************************************************************************
;*                                                                          *
;* I/O routines                                                             *
;*                                                                          *
;****************************************************************************

;****************************************************************************
detect_device   PROC H,IO_PORT,INTR,DMA,DRQ  
                USES ds,si,di           ;Attempt to detect hardware

                pushf
                cli
                cld

                IFDEF IBMPC

                mov ax,1                ;IBM speaker always present

                ELSEIFDEF TANDY

                mov ax,0f000h           ;search PC BIOS for string 'Tandy'
                mov es,ax
                mov di,0
                mov cx,65535
                mov al,'T'
__search_T:     repne scasb
                jne __not_found
                cmp WORD PTR es:[di],'na'
                jne __search_T
                cmp WORD PTR es:[di+2],'yd'
                jne __search_T
                jmp __exit              ;found, assume Tandy sound available
__not_found:    mov ax,0              

ELSEIFDEF CMS

call DetectCMS
;mov ax,1; Temp

                ENDIF

__exit:         POP_F
                ret
                ENDP

;****************************************************************************
reset_synth     PROC                    ;Init hardware regs
                USES ds,si,di

                pushf                  
                cli

                IFDEF IBMPC

                in al,61h
                and al,11111100b
                out 61h,al              ;turn the speaker off

                ELSEIFDEF TANDY

                mov al,9fh              ;turn off any active sounds
                out 0c0h,al
                mov al,0bfh
                out 0c0h,al
                mov al,0dfh
                out 0c0h,al

                mov al,68h              ;enable internal speaker
                out 61h,al

ELSEIFDEF CMS

call cmsReset
                                        ;CMS rev 1.0: chips are zeroed, so
                                        ;clear the shadow copies and slots too
                mov di,0
__rs_oct:       mov CmsOctaveStore[di],0
                inc di
                cmp di,6
                jne __rs_oct
                mov ChanEnableReg,0
                mov ChanEnableReg+1,0
                mov di,0
__rs_lf:        mov CmsLastFreq[di],0
                inc di
                cmp di,12
                jne __rs_lf
                mov NoiseParamReg,0
                mov NoiseParamReg+1,0
                mov NoiseEnableReg,0
                mov NoiseEnableReg+1,0
                call init_synth
                ENDIF

                POP_F
                ret
                ENDP

;****************************************************************************
;*                                                                          *
;*  Timbre cache management / related API calls                             *
;*                                                                          *
;****************************************************************************

;****************************************************************************
protect_timbre  PROC H,Bank:BYTE,Num:BYTE

                ret
                ENDP

;****************************************************************************
unprotect_timbre PROC H,Bank:BYTE,Num:BYTE            

                ret
                ENDP

;****************************************************************************
timbre_status   PROC H,Bank:BYTE,Num:BYTE            
                USES ds,si,di           ;Return 0 if timbre not resident
                pushf 
                cli

                mov ax,1                ;(no timbres needed)

                POP_F
                ret
                ENDP

;****************************************************************************
get_cache_size  PROC H
                USES ds,si,di
                pushf
                cli

                mov ax,DEF_TC_SIZE

                POP_F
                ret
                ENDP

;****************************************************************************
define_cache    PROC H,Addr:FAR PTR,Size

                ret
                ENDP

;****************************************************************************
get_request     PROC H,Sequence
                USES ds,si,di
                pushf
                cli

                mov ax,-1

                POP_F
                ret
                ENDP

;****************************************************************************
install_timbre  PROC H,Bank:BYTE,Num:BYTE,Addr:FAR PTR

                ret
                ENDP

;****************************************************************************
;*                                                                          *
;*  MIDI interpreter and related procedures                                 *
;*                                                                          *
;****************************************************************************

                IF EMULATE_MOD
serve_synth     PROC                    ;Update simulated modulation         
                USES ds,si,di           ;Called once per quantization interval

                add MOD_accum,MOD_RATE
                cmp MOD_accum,QUANT_RATE
                jae __do_M_period
                ret

__do_M_period:  sub MOD_accum,QUANT_RATE

                xor MOD_sign,1

                mov si,0                ;mark appropriate voice parameters
__flag_slot:    cmp S_status[si],FREE   ;as "changed"
                je __flag_next
                mov bl,S_channel[si]
                mov bh,0
                mov al,MOD_DEPTH
                mul MIDI_mod[bx]
                cmp MOD_sign,0
                je __store
                neg ax
__store:        mov bx,si
                mov S_mod_value[si][bx],ax
                or S_update[si],U_FREQ
                call update_voice C,si  ;update the hardware registers
__flag_next:    inc si
                cmp si,NUM_SLOTS
                jne __flag_slot

                ret
                ENDP
                ENDIF

                IFDEF CMS
;****************************************************************************
vib_steps       PROC Slot               ;CMS rev 3.0: vibrato of a slot in
                LOCAL depth,factor      ;1/16 semitone (-8..8), result in AX
                USES ds,si,di

                mov si,[Slot]
                mov bl,S_channel[si]
                mov bh,0
                mov di,bx               ;DI = channel
                mov al,MIDI_mod[bx]     ;depth = larger of CC1 and automatic
                cmp al,S_vib_auto[si]
                jae __vs_d
                mov al,S_vib_auto[si]
__vs_d:         or al,al
                jz __vs_zero
                mov ah,0
                mov depth,ax
                mov al,S_age[si]
                cmp al,CMS_VIB_DELAY
                jb __vs_zero            ;vibrato not started yet
                sub al,CMS_VIB_DELAY
                cmp al,CMS_VIB_RAMP
                jae __vs_full
                mov bl,127
                mul bl
                mov bl,CMS_VIB_RAMP
                div bl                  ;AL = age*127/RAMP
                mov ah,0
                jmp __vs_f
__vs_full:      mov ax,127
__vs_f:         mov factor,ax
                mov bx,di
                mov al,MIDI_vphase[bx]
                shr al,1
                shr al,1                ;phase/4 = 0..63
                mov bl,al
                mov bh,0
                mov al,vibWave[bx]
                cbw                     ;AX = -64..64
                imul depth              ;DX:AX = wave * depth
                mov cx,127
                idiv cx
                imul factor
                idiv cx
                mov cx,CMS_VIB_STEPS
                imul cx                 ;AX = -512..512
                cmp ax,0
                jl __vs_neg
                add ax,32
                mov cl,6
                sar ax,cl
                ret
__vs_neg:       neg ax
                add ax,32
                mov cl,6
                sar ax,cl
                neg ax
                ret
__vs_zero:      mov ax,0
                ret
                ENDP

serve_synth     PROC                    ;CMS: envelope tick, called
                USES ds,si,di           ;QUANT_RATE times/second by
                                        ;serve_driver: vibrato (rev 3.0),
                                        ;attack/decay (2.0/3.0), release.
                IF CMS_PROGRAMS
                mov bx,0
__ss_ph:        add MIDI_vphase[bx],CMS_VIB_RATE
                inc bx
                cmp bx,NUM_CHANS
                jne __ss_ph
                ENDIF

                mov si,0
__ss_slot:      cmp S_status[si],FREE
                je __ss_next
                IF CMS_DRUMS
                cmp S_drum[si],0
                je __ss_nodrum
                cmp S_voice[si],-1      ;drum without a voice: drop it
                jne __ss_dvoice
                mov S_status[si],FREE
                jmp __ss_next
__ss_dvoice:    cmp S_dec_remain[si],0  ;faded out on the last tick: free
                jne __ss_dlive
                call release_voice C,si
                mov S_status[si],FREE
                jmp __ss_next
__ss_dlive:     cmp S_drum[si],1        ;tone drum: pitch falls to the key
                jne __ss_env
                cmp S_vib[si],0
                je __ss_env
                mov al,S_vib[si]
                sub al,S_sweep[si]
                jns __ss_swok
                mov al,0
__ss_swok:      mov S_vib[si],al
                or S_update[si],U_FREQ OR U_PITCH
                call update_voice C,si
                jmp __ss_env
__ss_nodrum:
                ENDIF
                cmp S_voice[si],-1
                je __ss_next
                cmp S_age[si],255
                je __ss_aged
                inc S_age[si]
__ss_aged:
                IF CMS_PROGRAMS
                call vib_steps C,si
                cmp al,S_vib[si]
                je __ss_novib
                mov S_vib[si],al
                or S_update[si],U_FREQ OR U_PITCH
                call update_voice C,si  ;frequency only (see CmsFreq)
__ss_novib:
                ENDIF
                cmp S_status[si],KEYOFF
                je __ss_rel
                cmp S_status[si],KEYON
                jne __ss_next
                cmp S_dec_remain[si],0  ;decay running?
                jne __ss_env
                cmp S_att[si],0         ;or attack ramp running?
                je __ss_next
                mov al,S_age[si]
                cmp al,S_att[si]
                ja __ss_next
__ss_env:       cmp S_dec_remain[si],0
                je __ss_nodec
                dec S_dec_remain[si]
                mov al,S_dec_remain[si] ;frac = remain*127/total
                mov bl,127
                mul bl
                mov bl,S_dec_total[si]
                div bl
                mov bl,al               ;v = frac*frac/127
                mul bl
                mov bl,127
                div bl
                mov dl,al
                mov al,127              ;v = sus + v*(127-sus)/127
                sub al,S_sus[si]
                mul dl
                mov bl,127
                div bl
                add al,S_sus[si]
                jmp __ss_att
__ss_nodec:     mov al,127              ;decay finished: hold the sustain level
                cmp S_dec_total[si],0
                je __ss_att
                mov al,S_sus[si]
__ss_att:       cmp S_att[si],0
                je __ss_set
                mov bl,S_age[si]
                cmp bl,S_att[si]
                jae __ss_set
                mov dl,al               ;attack: v = v * (age*127/att) / 127
                mov al,bl
                mov bl,127
                mul bl
                mov bl,S_att[si]
                div bl
                mul dl
                mov bl,127
                div bl
__ss_set:       cmp al,S_env[si]
                je __ss_next
                mov S_env[si],al
                or S_update[si],U_KSLTL
                call update_voice C,si  ;amplitude only (see __KSLTL)
                jmp __ss_next
__ss_rel:       dec S_rel_remain[si]
                jz __ss_free
                mov al,S_rel_env[si]    ;env = rel_env*remain/rel_total
                mov bl,S_rel_remain[si]
                mul bl
                mov bl,S_rel_total[si]
                div bl
                mov S_env[si],al
                or S_update[si],U_KSLTL
                call update_voice C,si
                jmp __ss_next
__ss_free:      call release_voice C,si ;fade finished: silence and free
                mov S_status[si],FREE
__ss_next:      inc si
                cmp si,NUM_SLOTS
                jne __ss_slot

                ret
                ENDP
                ENDIF

;****************************************************************************
init_synth      PROC                    ;Init MIDI synthesizer emulation
                USES ds,si,di
                pushf           
                cli
                cld

                mov di,0
__init_chans:   mov MIDI_voices[di],0
                mov MIDI_prog[di],0
                mov MIDI_vphase[di],0
                mov MIDI_pan[di],64
                inc di
                cmp di,NUM_CHANS
                jne __init_chans

                mov di,0
__init_slots:   mov S_status[di],FREE
                mov bx,di
                mov S_mod_value[di][bx],0
                inc di
                cmp di,NUM_SLOTS
                jne __init_slots

                mov di,0
__init_voices:  mov V_channel[di],-1
                inc di
                cmp di,NUM_VOICES
                jne __init_voices

                mov MOD_accum,0
                mov MOD_sign,0

                mov last_val_l,-1
                mov last_val_h,-1

                POP_F
                ret
                ENDP

;****************************************************************************
assign_voice    PROC Slot               ;Allocate hardware voice to slot
                USES ds,si,di
                IFDEF CMS
                mov si,[Slot]           ;CMS rev 6.1: update_priority may have
                cmp S_voice[si],-1      ;given the slot a voice already; a
                je __av_go              ;second one would leak and keep sounding
                ret
__av_go:
                ENDIF
                mov bx,-1               ;try to find an unassigned voice
__search_free:  inc bx
                cmp bx,NUM_VOICES
                je __seize_voice        ;(# of active slots > # of voices)
                cmp V_channel[bx],-1   
                jne __search_free

                mov si,[Slot]           ;found free voice, assign it to slot
                mov S_voice[si],bl
                mov di,bx
                mov bl,S_channel[si]
                inc MIDI_voices[bx]
                mov V_channel[di],bl

                mov S_update[si],U_ALL_REGS
                call update_voice C,si  ;update the hardware
                ret

__seize_voice:  call update_priority    ;assign voice based on priority search
                ret                     
                ENDP

;****************************************************************************
release_voice   PROC Slot               ;Release slot's voice
                USES ds,si,di

                mov si,[Slot]

                cmp S_voice[si],-1   
                je __exit            

                and S_BLOCK[si],11011111b
                or S_update[si],U_FREQ  ;force KON = 0...

                call update_voice C,si  ;...silence any note...

                mov bh,0                ;...and deallocate the voice
                mov bl,S_channel[si]     
                dec MIDI_voices[bx]
                mov bl,S_voice[si]
                mov V_channel[bx],-1

                mov S_voice[si],-1

__exit:         ret
                ENDP

;****************************************************************************
VAL_SHIFT       MACRO
                IFDEF TANDY

                mov cl,ah
                mov ch,0
                shl cx,1
                shl cx,1
                shl cx,1
                shl cx,1
                or cl,al
                mov ax,cx

                ENDIF
                ENDM

RECOMBINE       MACRO
                IFDEF TANDY

                mov cx,ax
                shr cx,1
                shr cx,1
                shr cx,1
                shr cx,1
                mov ah,cl
                and al,0fh

                ENDIF
                ENDM


update_voice    PROC Slot               ;Update hardware regs for slot
                USES ds,si,di
                LOCAL voice,vol:BYTE
                LOCAL f_num
                LOCAL val_l:BYTE,val_h:BYTE
                LOCAL pitch,notenum,mid_val
LOCAL lvol:BYTE,rvol:BYTE
                LOCAL MOD_value
                NOJUMPS                                                   

                mov si,[Slot]           ;update only requested parameters for
                                        ;speed
                mov bl,S_voice[si]
                cmp bl,-1               
                je __exit               ;no hardware voice assigned, exit

                mov bh,0
                mov ah,0
                mov voice,bx            ;voice #

                test S_update[si],U_KSLTL
                jnz __go_KSLTL
__KSLTL_done:   test S_update[si],U_FREQ
                jnz __go_FREQ           ;(update FREQ's KeyOn bit last)
__FREQ_done:
__exit:         ret

__go_KSLTL:     jmp __KSLTL
__go_FREQ:      jmp __FREQ

;----------------------------------------------------------------------------
__KSLTL:        IFDEF IBMPC

                ELSE;IFDEF TANDY

                mov di,WORD PTR S_channel[si]
                and di,0fh              ;DI = MIDI channel

                mov al,MIDI_vol[di]
                mul MIDI_express[di]
                shl ax,1                ;(AX*2)/256 = AX/128 ~= AX/127
                mov al,ah
                cmp al,1
                sbb al,-1               ;(error = 1/127 units; round up if !0)
                mul S_velocity[si]
                shl ax,1
                mov al,ah
                cmp al,1
                sbb al,-1               ;(error = 1/127 units; round up if !0)

                IFDEF CMS
                mul S_env[si]           ;CMS rev 1.0: times envelope level
                shl ax,1
                mov al,ah
                cmp al,1
                sbb al,-1
                ENDIF

                mov ah,0
                mov bx,ax               ;BX=composite (vol+expression) volume

                IFDEF CMS
                mov dl,bl               ;CMS rev 4.0: DL = level 0-127
                mov al,MIDI_pan[di]     ;pan + chorus offset, clamped 0-127
                mov ah,0
                mov bl,S_vpan[si]
                mov bh,0
                test bl,80h
                jz __vp_pos
                mov bh,0ffh
__vp_pos:       add ax,bx
                cmp ax,0
                jge __vp_lo
                mov ax,0
__vp_lo:        cmp ax,127
                jle __vp_hi
                mov ax,127
__vp_hi:                                ;pan law as in SoftMPU: full level up
                mov cl,127              ;to the centre, falling to 0 at the
                cmp al,64               ;far side
                jbe __pan_l
                mov cl,127
                sub cl,al
                shl cl,1                ;CL = left gain, (127-pan)*2
__pan_l:        mov ch,127
                cmp al,64
                jae __pan_r
                mov ch,al
                shl ch,1                ;CH = right gain, pan*2
__pan_r:
                IF CMS_PAN_SWAP
                xchg cl,ch
                ENDIF
                mov al,dl
                mul cl
                mov bl,127
                div bl
                mov bl,al
                mov bh,0
                mov al,atten[bx]
                mov S_atten[si],al      ;left
                mov al,dl
                mul ch
                mov bl,127
                div bl
                mov bl,al
                mov bh,0
                mov al,atten[bx]
                mov S_attenR[si],al     ;right
                ELSE
                mov al,atten[bx]
                mov S_atten[si],al
                ENDIF

                IFDEF CMS
                IF CMS_AMP_ONLY
                test S_update[si],U_FREQ
                jnz __ksl_done          ;FREQ pass writes the amplitude too
                test S_BLOCK[si],00100000b
                jz __ksl_done           ;key is off, nothing to write
                mov al,S_atten[si]
                mov ah,0
                mov dl,S_attenR[si]
                mov dh,0
                call CmsAmp C,voice,ax,dx
                ELSE
                or S_update[si],U_FREQ  ;whole voice is rewritten
                ENDIF
                ELSE
                or S_update[si],U_FREQ  ;signal need to update keyon volume
                ENDIF
__ksl_done:

                ENDIF

                and S_update[si],NOT U_KSLTL
                jmp __KSLTL_done

;----------------------------------------------------------------------------
__FREQ:         test S_BLOCK[si],00100000b
                jnz __key_on            ;KON bit = 1; turn note on

                IFDEF IBMPC

                in al,61h               ;turn IBM speaker off
                and al,11111100b
                out 61h,al

                ELSEIFDEF TANDY

                mov bx,voice
                mov al,atten_reg[bx]
                or al,0fh               ;set maximum Tandy attenuation
                out 0c0h,al

ELSEIFDEF CMS

cmp S_drum[si],2                ;CMS rev 6.0: noise drum: noise off first
jne __no_noise_off
call CmsNoiseOff C,voice
__no_noise_off:
call CmsSound C,voice,0,0,0,0

                ENDIF
                jmp __end_freq

__key_on:       IFDEF CMS
                cmp S_drum[si],2        ;CMS rev 6.0: noise drum, no pitch
                jne __not_noise
                mov al,S_nparam[si]
                mov ah,0
                mov dl,S_atten[si]
                mov dh,0
                mov bl,S_attenR[si]
                mov bh,0
                call CmsNoiseOn C,voice,ax,dx,bx
                jmp __end_freq
__not_noise:
                ENDIF
                mov bl,S_channel[si]    ;get pitch bend word value
                mov bh,0
                mov al,MIDI_pitch_h[bx]
                mov ah,0
                mov cx,7
                shl ax,cl
                or al,MIDI_pitch_l[bx]
                mov pitch,ax            ;store it

                mov bl,S_note[si]       ;get key # 12-108
                mov bh,0
                mov al,S_transpose[si]
                cbw
                add bx,ax
                sub bx,KEY_BASE         ;normalize to 0-95 (CMS: A0 = 0)
__norm_1:       add bx,12
                cmp bx,0
                jl __norm_1
                add bx,12
__norm_2:       sub bx,12
                cmp bx,95
                jg __norm_2
                mov notenum,bx          ;store it

                IFDEF CMS
                mov ax,pitch            ;CMS rev 1.5: pitch in 1/16 semitone
                sub ax,2000h            ;(as in SoftMPU): bend -2000h..+1FFFh
                mov cx,CMS_BEND_RANGE
                imul cx                 ;DX:AX = bend * range in semitones
                mov cx,512              ;/ (2000h / 16) -> 1/16 semitone units
                idiv cx
                mov bx,notenum
                mov cl,4
                shl bx,cl               ;note in 1/16 semitone from A0
                add ax,bx
                mov dl,S_vib[si]        ;CMS rev 3.0: vibrato, signed
                mov dh,0
                test dl,80h
                jz __vb_pos
                mov dh,0ffh
__vb_pos:       add ax,dx
                mov dl,S_det[si]       ;CMS rev 5.0: chorus detune
                mov dh,0
                add ax,dx
                cmp ax,0
                jge __cp_lo
                mov ax,0
__cp_lo:        cmp ax,1535             ;octave 7, entry 191
                jle __cp_hi
                mov ax,1535
__cp_hi:        mov dx,0
                mov cx,192
                div cx                  ;AX = octave, DX = entry in octave
                mov val_h,al
                mov bx,dx
                mov al,pitchN[bx]
                mov val_l,al
                ELSE
                IF LINEAR_PITCH

                push si
                push di

                shl si,1
                mov ax,S_mod_value[si]
                mov MOD_value,ax

                mov bx,notenum          ;get upper and lower note value bounds
                sub bx,DEF_PITCH_RANGE
                jg __lin_1
                mov bx,0
__lin_1:        mov al,value_l[bx]
                mov ah,value_h[bx]
                VAL_SHIFT
                mov si,ax               ;SI=low value

                mov bx,notenum
                add bx,DEF_PITCH_RANGE
                cmp bx,95
                jb __lin_2
                mov bx,95
__lin_2:        mov al,value_l[bx]
                mov ah,value_h[bx]
                VAL_SHIFT
                mov di,ax               ;DI=high value

                mov bx,notenum
                mov al,value_l[bx]
                mov ah,value_h[bx]      
                VAL_SHIFT
                mov dx,ax               ;DX=0 value
                mov mid_val,dx          

                mov ax,pitch
                sub ax,2000h            ;E000=min 0=none 1FFF=max
                add ax,MOD_value
                cmp ax,0
                jl __neg
                sub di,dx
                mov dx,di               ;positive bend: DX = maximum 
                jmp __set
__neg:          sub dx,si               ;negative bend: DX = maximum 

__set:          imul dx
                mov cx,2000h
                idiv cx

                add ax,mid_val
                RECOMBINE
                mov val_l,al
                mov val_h,ah

                pop di
                pop si

                ELSE
                mov ax,pitch
                sub ax,1fffh

                mov cx,5                ;divide by 0x20, preserving sign
                sar ax,cl               ;(range now +0x100 to -0x0FF)

                mov cl,DEF_PITCH_RANGE
                mov ch,0                ;normally 12 (+0xc00 to -0xBF4)
                imul cx                 

                add ah,BYTE PTR notenum ;add computed note offset * 256
                add ax,8                ;add 1/32 to round to 1/16

                mov cx,4                ;derive true note #
                sar ax,cl               ;(expressed in 1/16 halftones)

                sub ax,(12*16)
__norm_3:       add ax,(12*16)
                cmp ax,0
                jl __norm_3
                add ax,(12*16)
__norm_4:       sub ax,(12*16)
                cmp ax,(96*16)-1
                jg __norm_4

                shr ax,1
                shr ax,1
                shr ax,1
                shr ax,1
                mov bx,ax          

                mov al,value_l[bx]
                mov val_l,al
                mov al,value_h[bx]
                mov val_h,al

                ENDIF                   ;LINEAR_PITCH
                ENDIF                   ;CMS

                IFDEF IBMPC

                mov bl,val_l            ;avoid redundant timer resets to
                mov bh,val_h            ;reduce clicks
                cmp bl,last_val_l
                jne __set_freq
                cmp bh,last_val_h
                je __on
__set_freq:     mov al,0b6h             ;program speaker frequency on Timer 2
                out 43h,al
                jmp $+2
                mov al,bl
                out 42h,al
                jmp $+2
                mov al,bh
                out 42h,al
                jmp $+2
                mov last_val_l,bl
                mov last_val_h,bh
__on:           in al,61h
                or al,00000011b
                out 61h,al              ;turn the PC speaker on

                ELSEIFDEF TANDY

                mov di,voice            ;set Tandy freq, keyon level
                mov al,part_reg[di]
                or al,val_l
                out 0c0h,al
                jmp $+2
                mov al,val_h
                out 0c0h,al
                jmp $+2
                mov al,atten_reg[di]
                or al,S_atten[si]
                out 0c0h,al

ELSEIFDEF CMS
xor ah,ah
mov al,val_l; ax = frequence

xor ch,ch
mov cl,val_h; cx = octave
test S_update[si],U_PITCH       ;CMS rev 3.0: vibrato step only needs
jz __cms_full                   ;the frequency written
call CmsFreq C,voice,ax,cx
jmp __end_freq
__cms_full:
xor dh,dh
                mov dl,S_atten[si]; dx = amplitude
;mov dx,15

mov bl,S_attenR[si]
mov bh,0
call CmsSound C,voice,ax,cx,dx,bx

                ENDIF                   ;TANDY

__end_freq:     and S_update[si],NOT (U_FREQ OR U_PITCH)
                jmp __FREQ_done

                JUMPS
                ENDP

;****************************************************************************
update_priority PROC                    ;Maintain synthesizer voice priority
                LOCAL vcount,low_p,high_p
                USES ds,si,di

                mov dx,0                ;zero active slot count

                mov si,-1              
__get_priority: inc si                  ;build adjusted priority table and
                cmp si,NUM_SLOTS        ;reallocate voices if necessary
                je __chk_demand
                cmp S_status[si],FREE
                je __get_priority

                inc dx                  ;slot active, bump count
                mov bx,si
                mov di,WORD PTR S_channel[si]
                and di,0fh              ;DI = slot's MIDI channel
                mov ax,0ffffh           
                cmp MIDI_vprot[di],64   ;priority = max if voice protection on
                jge __adj_priority       
                mov ax,S_p_val[bx][si]  
__adj_priority: mov cl,MIDI_voices[di]  ;AX = slot's base priority        
                mov ch,0
                sub ax,cx               ;priority -= # of voices in channel
                jnc __set_priority
                mov ax,0
__set_priority:
                IFDEF CMS
                cmp S_status[si],KEYOFF
                jne __prio_ok
                mov ax,0                ;CMS rev 1.0: fading slot = lowest
__prio_ok:
                ENDIF
                mov S_V_priority[bx][si],ax
                jmp __get_priority

__chk_demand:   cmp dx,NUM_VOICES       ;more active slots than voices?
                jbe __exit              ;no, exit

                mov vcount,dx

__sort_p_list:  mov ax,0                ;set AX = unvoiced highest priority                
                mov dx,-1               ;set DX = voiced lowest priority
                mov high_p,-1           ;CMS rev 6.4: no stale slot numbers (a
                mov low_p,-1            ;fading slot has priority 0, so "0 < 0"
                                        ;did not stop the loop when no unvoiced
                                        ;slot was left, and the voice went to
                                        ;the slot of the previous round and
                                        ;leaked: a note that sounded forever)
                mov si,-1               
__for_slot:     inc si                  
                cmp si,NUM_SLOTS
                je __reassign
                cmp S_status[si],FREE
                je __for_slot
                mov bx,si
                mov di,S_V_priority[bx][si]
                cmp S_voice[si],-1      
                jne __chk_low           
                cmp di,ax               
                jb __for_slot         
                mov ax,di              
                mov high_p,si           ;highest-priority unvoiced slot index
                jmp __for_slot
__chk_low:      cmp di,dx               
                ja __for_slot
                mov dx,di               
                mov low_p,si            ;lowest-priority voiced slot index
                jmp __for_slot

__reassign:     cmp high_p,-1           ;no unvoiced slot left: done
                je __exit
                cmp low_p,-1            ;no voiced slot: done
                je __exit
                cmp ax,dx               ;highest unvoiced < lowest voiced?
                jb __exit               ;yes, we're done

                mov si,low_p
                mov bh,0
                mov bl,S_voice[si]    
                DBG '+'

                push bx
                call release_voice C,si
                mov S_status[si],FREE   ;release any slots deallocated...
                pop bx               

                mov si,high_p
                mov S_voice[si],bl
                mov di,bx
                mov bl,S_channel[si]
                inc MIDI_voices[bx]
                mov V_channel[di],bl

                mov S_update[si],U_ALL_REGS
                call update_voice C,si  ;update the hardware

                dec vcount
                jnz __sort_p_list       ;keep sorting until priorities valid

__exit:         ret
                ENDP


;****************************************************************************
slot_phase      PROC Slot                   ;Set up slot parameters
                USES ds,si,di

                mov si,[Slot]
                mov bx,si              
                shl bx,1

                mov S_BLOCK[si],00100000b   ;set KON, clear BLOCK mask

                mov S_env[si],127           ;CMS rev 1.0: full level

                mov S_p_val[bx],32767       ;instrument priority = average

                mov S_update[si],U_ALL_REGS ;flag all registers "dirty"

                IFDEF CMS                   ;CMS rev 2.0: envelope data of
                mov S_dec_total[si],0       ;the channel's program
                mov S_dec_remain[si],0
                mov S_sus[si],0
                mov S_rel_total[si],CMS_REL_TICKS
                mov S_drum[si],0
                mov S_age[si],0
                mov S_vpan[si],0
                mov S_det[si],0
                mov S_att[si],0
                mov S_vib_auto[si],0
                mov S_vib[si],0
                IF CMS_PROGRAMS
                mov bl,S_channel[si]
                mov bh,0
                cmp bl,9                    ;channel 10: no program data yet
                je __sp_done
                mov bl,MIDI_prog[bx]
                and bx,7fh
                mov al,prog_decay[bx]
                mov S_dec_total[si],al
                mov S_dec_remain[si],al
                mov al,prog_sus[bx]
                mov S_sus[si],al
                mov al,prog_rel[bx]
                mov S_rel_total[si],al
                IF CMS_ATTACK
                mov al,prog_att[bx]
                mov S_att[si],al
                or al,al
                jz __sp_noatt
                mov S_env[si],0         ;starts silent, serve_synth ramps up
__sp_noatt:
                ENDIF
                IF CMS_AUTOVIB
                mov al,prog_vib[bx]
                mov S_vib_auto[si],al
                ENDIF
                IF CMS_GAIN
                mov al,prog_gain[bx]    ;CMS rev 4.0: velocity * gain / 127
                cmp al,127
                je __sp_gain
                mov dl,al
                mov al,S_velocity[si]
                mul dl
                add ax,63               ;CMS rev 6.5: round, do not truncate
                mov dl,127
                div dl
                or al,al
                jnz __sp_g2
                mov al,1
__sp_g2:        mov S_velocity[si],al
__sp_gain:
                ENDIF
__sp_done:
                ENDIF
                ENDIF

                ret
                ENDP

;****************************************************************************
start_release   PROC Slot                   ;CMS rev 1.0: begin note release
                USES ds,si,di               ;(other devices: cut at once)

                mov si,[Slot]
                IFDEF CMS
                IF CMS_RELEASE
                cmp S_voice[si],-1          ;no hardware voice: nothing to
                je __cut                    ;fade
                mov al,S_env[si]
                or al,al
                jz __cut
                cmp S_rel_total[si],0
                je __cut
                mov S_rel_env[si],al
                mov al,S_rel_total[si]
                mov S_rel_remain[si],al
                mov S_status[si],KEYOFF     ;serve_synth fades it out
                ret
                ENDIF
                ENDIF
__cut:          call release_voice C,si
                mov S_status[si],FREE
                ret
                ENDP

                IFDEF CMS
;****************************************************************************
chorus_setup    PROC Slot               ;CMS rev 5.0: decide whether a note
                LOCAL prog,det,partner  ;gets a chorus partner. If so, set up
                USES ds,si,di           ;a second slot (same key, detuned,
                                        ;panned apart); returns AX = its
                                        ;number or -1. Same rules as SoftMPU.
                IF CMS_CHORUS
                IF CMS_PROGRAMS
                mov si,[Slot]
                mov bl,S_channel[si]
                mov bh,0
                cmp bl,9                ;channel 10: no chorus
                je __cs_none
                mov bl,MIDI_prog[bx]
                and bx,7fh
                mov prog,bx
                mov al,prog_det[bx]
                or al,al
                jz __cs_none
                mov ah,0
                mov det,ax
                mov bx,0                ;count free voices
                mov cx,0
__cs_cnt:       cmp V_channel[bx],-1
                jne __cs_nx
                inc cx
__cs_nx:        inc bx
                cmp bx,NUM_VOICES
                jne __cs_cnt
                cmp cx,CMS_CHORUS_MINFREE
                jb __cs_none
                mov di,0                ;find a free slot for the partner
__cs_slot:      cmp S_status[di],FREE
                je __cs_found
                inc di
                cmp di,NUM_SLOTS
                jne __cs_slot
                jmp __cs_none
__cs_found:     mov partner,di
                mov al,S_velocity[si]   ;first voice: velocity * 112/127
                mov dl,CMS_PAIR_LEVEL
                mul dl
                mov dl,127
                div dl
                or al,al
                jnz __cs_v2
                mov al,1
__cs_v2:        mov S_velocity[si],al
                mov S_vpan[si],-CMS_CHORUS_SPREAD
                mov bl,S_channel[si]    ;second voice: copy the note
                mov S_channel[di],bl
                mov bl,S_keynum[si]
                mov S_keynum[di],bl
                mov bl,S_note[si]
                mov S_note[di],bl
                mov S_transpose[di],0
                mov S_sustain[di],0     ;(status stays FREE until note_on has
                mov S_voice[di],-1      ;given the first voice a voice, rev 6.1)
                call slot_phase C,di    ;envelope data of the program
                mov di,partner
                mov bx,prog
                mov dl,prog_cs[bx]      ;second voice: velocity * cs/127
                mov al,S_velocity[si]
                mul dl
                mov dl,127
                div dl
                or al,al
                jnz __cs_v3
                mov al,1
__cs_v3:        mov S_velocity[di],al
                mov S_vpan[di],CMS_CHORUS_SPREAD
                mov ax,det
                mov S_det[di],al
                mov bx,di
                shl bx,1
                mov S_p_val[bx],30000   ;stolen before the first voice
                mov ax,di
                ret
                ENDIF
                ENDIF
__cs_none:      mov ax,-1
                ret
                ENDP
                ENDIF

                IFDEF CMS
                IF CMS_DRUMS
;****************************************************************************
drum_free       PROC Note               ;CMS rev 6.0: stop drum slots of a key
                USES ds,si,di
                mov al,BYTE PTR [Note]
                mov si,0
__df_slot:      cmp S_status[si],FREE
                je __df_next
                cmp S_drum[si],0
                je __df_next
                cmp S_keynum[si],al
                jne __df_next
                call release_voice C,si
                mov S_status[si],FREE
                mov al,BYTE PTR [Note]
__df_next:      inc si
                cmp si,NUM_SLOTS
                jne __df_slot
                ret
                ENDP

;****************************************************************************
drum_noise_voice PROC Param             ;free voice whose noise generator (one
                LOCAL v,first           ;per 3 voices) is not busy with noise
                USES ds,si,di           ;of another rate; AX = voice or -1
                mov v,0
__dn_v:         mov bx,v
                cmp V_channel[bx],-1
                jne __dn_next
                mov ax,bx
                mov bl,3
                div bl
                mul bl                  ;AX = first voice of its group of 3
                mov first,ax
                mov si,0
__dn_s:         cmp S_status[si],FREE
                je __dn_sn
                cmp S_drum[si],2
                jne __dn_sn
                mov al,S_nparam[si]
                cmp al,BYTE PTR [Param]
                je __dn_sn
                mov al,S_voice[si]
                cmp al,-1
                je __dn_sn
                mov ah,0
                mov bx,first
                cmp ax,bx
                jb __dn_sn
                add bx,3
                cmp ax,bx
                jb __dn_next            ;group busy at another rate
__dn_sn:        inc si
                cmp si,NUM_SLOTS
                jne __dn_s
                mov ax,v
                ret
__dn_next:      inc v
                cmp v,NUM_VOICES
                jne __dn_v
                mov ax,-1
                ret
                ENDP

;****************************************************************************
drum_voice      PROC Note,Velo,Noise,Param,Lvl,Decay,Key,Sweep,Step
                USES ds,si,di           ;start one voice of a drum
                mov si,0
__dv_find:      cmp S_status[si],FREE
                je __dv_slot
                inc si
                cmp si,NUM_SLOTS
                jne __dv_find
                mov si,0                ;no free slot: take a fading one
__dv_rel:       cmp S_status[si],KEYOFF
                je __dv_take
                inc si
                cmp si,NUM_SLOTS
                jne __dv_rel
                ret
__dv_take:      call release_voice C,si
                mov S_status[si],FREE
__dv_slot:      mov al,BYTE PTR [Note]
                mov S_keynum[si],al
                mov S_channel[si],9
                mov S_transpose[si],0
                mov S_status[si],KEYON
                mov S_sustain[si],0
                mov S_voice[si],-1
                call slot_phase C,si    ;(channel 10: no program data)
                mov al,BYTE PTR [Velo]  ;velocity curve: velo*velo/100,
                mul al                  ;100 stays 100, then * level/127
                mov bl,100
                div bl
                cmp al,127
                jbe __dv_v
                mov al,127
__dv_v:         mov dl,BYTE PTR [Lvl]
                mul dl
                mov bl,127
                div bl
                mov S_velocity[si],al
                mov al,BYTE PTR [Decay]
                mov S_dec_total[si],al
                mov S_dec_remain[si],al
                mov S_sus[si],0
                mov al,BYTE PTR [Param]
                mov S_nparam[si],al
                mov al,BYTE PTR [Step]
                mov S_sweep[si],al
                mov bx,si
                shl bx,1
                mov S_p_val[bx],31000   ;stolen before sustained notes
                cmp [Noise],0
                je __dv_tone
                mov S_drum[si],2
                mov S_note[si],0
                mov S_vib[si],0
                call drum_noise_voice C,[Param]
                cmp ax,-1
                je __dv_generic
                mov bx,ax               ;take that voice directly
                mov S_voice[si],al
                mov V_channel[bx],9
                inc MIDI_voices+9
                mov S_update[si],U_ALL_REGS
                call update_voice C,si
                jmp __dv_done
__dv_tone:      mov S_drum[si],1
                mov ax,[Key]            ;t_key is a MIDI note, as in SoftMPU
                add ax,KEY_BASE-33      ;(adds 0 for KEY_BASE 33; update_voice
                                        ;subtracts KEY_BASE and folds to 0-95)
                mov S_note[si],al
                mov ax,[Sweep]
                mov cl,4
                shl ax,cl
                mov S_vib[si],al        ;starts sweep semitones too high
__dv_generic:   call assign_voice C,si
__dv_done:      cmp S_voice[si],-1
                jne __dv_ret
                mov S_status[si],FREE   ;no voice available: drop the drum
__dv_ret:       ret
                ENDP

;****************************************************************************
drum_hit        PROC Note,Velo          ;GM drum note 35-59 on channel 10
                LOCAL idx
                USES ds,si,di
                mov ax,[Note]
                cmp ax,35
                jb __dh_exit
                cmp ax,59
                ja __dh_exit
                sub ax,35
                mov cl,4
                shl ax,cl               ;16 bytes per drum
                mov idx,ax
                cmp [Note],42           ;closed and pedal hi-hat choke
                je __dh_choke           ;the open hi-hat
                cmp [Note],44
                jne __dh_restart
__dh_choke:     call drum_free C,46
__dh_restart:   call drum_free C,[Note] ;the same drum again restarts it
                mov bx,idx
                cmp WORD PTR drum_tab[bx+2],0
                je __dh_tone            ;no noise part
                call drum_voice C,[Note],[Velo],1,drum_tab[bx],drum_tab[bx+4],drum_tab[bx+2],0,0,0
__dh_tone:      mov bx,idx
                cmp WORD PTR drum_tab[bx+12],0
                je __dh_exit            ;no tone part
                call drum_voice C,[Note],[Velo],0,0,drum_tab[bx+14],drum_tab[bx+12],drum_tab[bx+6],drum_tab[bx+8],drum_tab[bx+10]
__dh_exit:      ret
                ENDP
                ENDIF
                ENDIF

;****************************************************************************
note_off        PROC Chan:BYTE,Note:BYTE
                USES ds,si,di           ;Turn MIDI note off

                mov si,-1               ;find all slots in which note is
__next_slot:    mov al,[Note]           ;playing
                mov bl,[Chan]
__find_note:    inc si
                cmp si,NUM_SLOTS
                je __exit
                cmp S_status[si],KEYON  
                jne __find_note
                IFDEF CMS
                cmp S_drum[si],0        ;CMS rev 6.0: drums ignore Note Off
                jne __find_note
                ENDIF
                cmp S_keynum[si],al
                jne __find_note
                cmp S_channel[si],bl
                jne __find_note

                mov bh,0
                cmp MIDI_sus[bx],64
                jge __sustained

                call start_release C,si ;fade out (CMS) or release at once
                jmp __next_slot

__sustained:    mov S_sustain[si],1
                jmp __next_slot

__exit:         ret

                ENDP

;****************************************************************************
note_on         PROC Chan,Note,Velocity ;Turn MIDI note on
                USES ds,si,di

                mov di,[Chan]     

                mov si,0
__find_slot:    cmp S_status[si],FREE
                je __slot_found
                inc si                  ;find a free virtual voice slot
                cmp si,NUM_SLOTS
                jne __find_slot
                IFDEF CMS
                mov si,0                ;CMS rev 1.0: no free slot, take one
__find_rel:     cmp S_status[si],KEYOFF ;that is only fading out
                je __take_rel
                inc si
                cmp si,NUM_SLOTS
                jne __find_rel
                DBG '#'
                jmp __exit
__take_rel:     call release_voice C,si
                mov S_status[si],FREE
                jmp __slot_found
                ELSE
                DBG '#'
                jmp __exit              ;exit if no virtual voice available
                ENDIF

__slot_found:   mov ax,[Chan]           ;establish MIDI channel
                mov S_channel[si],al    

                mov dx,[Note]
                mov S_keynum[si],dl     ;save MIDI key #

                mov S_note[si],dl
                mov S_transpose[si],0   ;(no transposition)

                IF VEL_SENS             
                mov ax,[Velocity]       ;establish note velocity
                IF VEL_TRUE EQ 0        ;CMS rev 6.2: "IF NOT VEL_TRUE" is a bitwise
                                        ;NOT (NOT 1 = -2, true), so the reduced
                                        ;velocity table was always used
                shr al,1
                shr al,1
                shr al,1
                lea bx,vel_graph        ;scale back velocity sensitivity to 
                xlat cs:[bx]            ;reduce perceived playback noise
                ENDIF
                ELSE
                mov al,127              ;default velocity = 127
                ENDIF
                mov S_velocity[si],al

                mov S_status[si],KEYON  ;flag note "on" in slot

                mov S_sustain[si],0     ;init sustained flag

                call slot_phase C,si    ;set up BNK timbre in slot

                mov S_voice[si],-1

                IFDEF CMS
                call chorus_setup C,si  ;AX = chorus partner slot or -1
                push ax
                call assign_voice C,si  ;assign hardware voice to slot
                pop ax
                cmp ax,-1
                je __exit
                mov bx,ax
                mov S_status[bx],KEYON  ;partner becomes active only now
                call assign_voice C,ax  ;...and to the partner
                ELSE
                call assign_voice C,si  ;assign hardware voice to slot
                ENDIF

__exit:         ret
                ENDP

;****************************************************************************
release_sustain PROC Chan:BYTE
                USES ds,si,di

                mov si,0                
__release_sus:  cmp S_status[si],FREE   
                je __next_sus
                mov al,[Chan]
                cmp S_channel[si],al
                jne __next_sus
                cmp S_sustain[si],0
                je __next_sus
                call note_off C,di,WORD PTR S_note[si]
__next_sus:     inc si
                cmp si,NUM_SLOTS
                jne __release_sus

                ret
                ENDP

;****************************************************************************
send_MIDI_message PROC Stat:BYTE,D1:BYTE,D2:BYTE       
                USES ds,si,di           ;Send MIDI Channel Voice message

                mov si,WORD PTR [D1]
                and si,0ffh             ;SI=data 1 / controller #
                mov di,WORD PTR [Stat]
                mov ax,di               
                and di,00fh             ;DI=channel
                and ax,0f0h             ;AX=status
                mov ch,0                ;CX=data byte 2
                mov cl,[D2]             

                cmp ax,0b0h             
                je __ctrl_change
                cmp ax,0e0h
                je __pitch
                cmp ax,080h
                je __note_off
                cmp ax,090h
                jne __chk_prg

                cmp di,MIN_TRUE_CHAN-1
                jb __exit
                cmp di,MAX_REC_CHAN-1
                ja __exit

                jcxz __note_off         ;implicit Note Off if velocity==0

                IFDEF CMS
                IF CMS_DRUMS
                cmp di,9                ;CMS rev 6.0: channel 10 = drums
                jne __not_drum
                call drum_hit C,si,cx
                ret
__not_drum:
                ENDIF
                ENDIF
                call note_on C,di,si,cx
                ret

__note_off:     call note_off C,di,si
__exit:         ret

__chk_prg:      IFDEF CMS
                cmp ax,0c0h             ;CMS rev 2.0: Program Change
                jne __exit
                mov ax,si
                and al,7fh
                mov MIDI_prog[di],al    ;(read when the next note starts)
                ENDIF
                ret

__pitch:        mov ax,si
                mov MIDI_pitch_l[di],al
                mov MIDI_pitch_h[di],cl
                mov al,U_FREQ
                jmp __flag_updates

__ctrl_change:  cmp si,VOICE_PROTECT
                je __vprot
                jmp __MIDI

__vprot:        mov MIDI_vprot[di],cl
                jmp __exit

__MIDI:         mov al,0
                lea bx,MIDI_mod
                cmp si,MODULATION
                je __MIDI_set
                mov al,U_KSLTL          ;Emulate MIDI controllers
                lea bx,MIDI_vol
                cmp si,PART_VOLUME
                je __MIDI_set
                lea bx,MIDI_express
                cmp si,EXPRESSION
                je __MIDI_set
                IFDEF CMS
                lea bx,MIDI_pan         ;CMS rev 4.0: CC10 pan
                cmp si,PANPOT
                je __MIDI_set
                ENDIF

                cmp si,SUSTAIN
                je __MIDI_sus
                cmp si,RESET_ALL_CTRLS
                je __MIDI_rac
                cmp si,ALL_NOTES_OFF
                je __MIDI_ano
                jmp __exit             

__MIDI_set:     mov cs:[bx][di],cl      ;save shadowed controller value

__flag_updates: mov bx,di
                mov si,0                ;mark appropriate voice parameters
__flag_slot:    cmp S_status[si],FREE   ;as "changed"
                je __flag_next
                cmp S_channel[si],bl
                jne __flag_next
                or S_update[si],al
                push ax
                push bx
                call update_voice C,si  ;update the hardware registers
                pop bx
                pop ax
__flag_next:    inc si
                cmp si,NUM_SLOTS
                jne __flag_slot
                jmp __exit

__MIDI_sus:     mov MIDI_sus[di],cl     ;log sustain value
                cmp cl,64               ;releasing sustain controller?
                jge __exit

                call release_sustain C,di 
                jmp __exit              ;yes, turn off any sustained notes 

__MIDI_ano:     mov si,0                ;turn off all notes playing in channel
__chk_note:     cmp S_status[si],KEYON
                jne __next_ano
                mov bx,di
                cmp S_channel[si],bl
                jne __next_ano
                call note_off C,di,WORD PTR S_note[si]
__next_ano:     inc si
                cmp si,NUM_SLOTS
                jne __chk_note
                jmp __exit

__MIDI_rac:     mov MIDI_sus[di],0
                call release_sustain C,di
                mov MIDI_mod[di],0
                mov MIDI_express[di],127 ;emulate Roland LAPC-1 RAC message
                IFDEF CMS
                mov MIDI_pan[di],64
                ENDIF
                mov MIDI_pitch_l[di],DEF_PITCH_L
                mov MIDI_pitch_h[di],DEF_PITCH_H
                mov al,U_KSLTL OR U_FREQ
                jmp __flag_updates

                ENDP

;****************************************************************************
;*                                                                          *
;*  Miscellaneous public (API-accessible) procedures                        *
;*                                                                          *
;****************************************************************************

describe_driver PROC H,IntRateProc:FAR PTR    
                USES ds,si,di           ;Return far ptr to DDT
                pushf
                cli

                mov dx,cs
                mov device_name_s,dx
                lea ax,DDT_2X

                POP_F
                ret
                ENDP

;****************************************************************************
send_cv_msg     PROC H,Stat,D1,D2       ;Send an explicit Channel Voice msg
                USES ds,si,di
                pushf
                cli

                call send_MIDI_message C,[Stat],[D1],[D2]

                POP_F
                ret
                ENDP

;****************************************************************************
send_sysex_msg  PROC H,AddrA:BYTE,AddrB:BYTE,AddrC:BYTE,Data:FAR PTR,Size,Wait

                ret
                ENDP

;****************************************************************************
write_display   PROC H,String:FAR PTR   ;Write string to display (unless NULL)

                ret
                ENDP


;* IntToAsc - Converts integer to ASCII string. This procedure is useful
;* only for assembly language, and is not intended to be C-callable.
;*
;* Shows:   Instructions - cwd     aam     xchg
;*
;* Entry:   AX = integer (9999 max)
;*
;* Return:  DX:AX = 4-digit ASCII number

IntToAsc PROC
cmp     ax,9999
ja      fire_exit
cwd                             ; Zero DX register
mov     cx, 100                 ; Divide AX by 100, yields
div     cx                      ;   AX=quotient, DX=remainder
aam                             ; Make digits unpacked BCD
or      ax, '00'                ; Convert to ASCII
xchg    ax, dx                  ; Do same thing for DX
aam
or      ax, '00'
jmp     printing_               ; Return DX:AX = ASCII number
fire_exit:
mov ax,'??'
mov dx,ax
printing_:
push ax
mov al,dh
int 29h
mov al,dl
int 29h
mov al,ah
int 29h
pop ax
int 29h
ret
IntToAsc ENDP
