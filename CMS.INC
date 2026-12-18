;DEBUG_CMS EQU 1
;CMS rev 1.0 (AIL2 stage 1): CmsAmp added at the end (amplitude-only write).

CMS_SB1_PROBE   EQU 1           ; 1 = if no Game Blaster card answers, look for any
                                ;     Sound Blaster DSP at 210h-260h and assume
                                ;     C/MS chips on its board (SB 1.0, or chips in
                                ;     the sockets of a 1.5 / 2.0); no version check
                                ; 0 = Game Blaster card only (old behaviour)
                                ; The chips cannot be read back, so a Sound Blaster
                                ; without them is reported as CMS as well.

DetectCMS PROC
IFDEF CMS
    ;-----------------------------
    ;    detect Game Blaster     :
    ;-----------------------------
CMS_TEST_CODE            EQU         0C6H

       MOV    DX,210h       ; start detect from port 210h 

PROBE_IO:
       ADD    DL,6                     ; write the test code to
       MOV    AL,CMS_TEST_CODE         ;   output port 2x6H
       OUT    DX,AL                    ; ...
       SUB    AL,AL
       ADD    DL,4                     ; read the data back from
       OUT    DX,AL
       IN     AL,DX                    ;   input port 2xAH
       CMP    AL,CMS_TEST_CODE         ; the same data ?
       JNE    CARD10                   ; no

       SUB    DL,4                     ; to ensure, try inverse data
       MOV    AL,NOT CMS_TEST_CODE     ; output port 2x6H
       OUT    DX,AL                    ; ...
       SUB    AL,AL
       ADD    DL,4                     ; read the data back from
       OUT    DX,AL
       IN     AL,DX                    ;   input port 2xAH
       CMP    AL,NOT CMS_TEST_CODE     ; the same data ?
       JNE    CARD10                   ; no

       SUB    DX,10       ; restore true base adrr (2xAh - 10 = DX)
       MOV    default_IO,dx       ; save current port
       MOV    AX,1       ; success
       RET
CARD10:

       ADD    DX,6       ; next true base adrr (2xAh + 6 = DX)
       CMP    DX,270h                  ; port < 270h ?
       JNE    PROBE_IO

IF CMS_SB1_PROBE
    ;--------------------------------------------------------------
    ; no Game Blaster card. Sound Blaster 1.0 (CT1320A) carries two
    ; SAA1099 chips at base+0..3 and 1.5 / 2.0 have sockets for them;
    ; the chips cannot be read back and the SB has no 2x6/2xA latch.
    ; Look for a DSP at every base 210h-260h (reset, wait for 0AAh)
    ; and assume the chips are there.
    ;--------------------------------------------------------------
       MOV    BX,210h
SB1_NEXT:
       MOV    DX,BX
       ADD    DX,6                     ; DSP reset port
       MOV    AL,1
       OUT    DX,AL
       MOV    CX,32                    ; hold reset for more than 3 us
SB1_HOLD:
       IN     AL,DX
       LOOP   SB1_HOLD
       XOR    AL,AL
       OUT    DX,AL                    ; release reset
       MOV    DX,BX
       ADD    DX,0Eh                   ; read buffer status
       MOV    CX,0FFFFh
SB1_WAIT:
       IN     AL,DX
       TEST   AL,80h                   ; bit 7 set = data ready
       JNZ    SB1_GOT
       LOOP   SB1_WAIT
       JMP    SHORT SB1_SKIP           ; nothing answers here
SB1_GOT:
       SUB    DX,4                     ; read data port 2xAh
       IN     AL,DX
       CMP    AL,0AAh                  ; DSP reset acknowledge
       JNE    SB1_SKIP
       MOV    default_IO,BX            ; the base of this Sound Blaster
       MOV    AX,1                     ; success
       RET
SB1_SKIP:
       ADD    BX,10h
       CMP    BX,270h
       JNE    SB1_NEXT
ENDIF
       XOR    AX,AX       ; failed
       RET

ENDIF
ENDP

cmsWrite        MACRO
IFDEF CMS
;
;parameters
;dx = port base+offset
;ah = register
;al = data

inc  dx
xchg al,ah
out  dx,al
dec  dx
xchg al,ah
out  dx,al

;ret

ENDIF
ENDM

cmsNull         PROC
IFDEF CMS
;
;parameters
;dx = port offset to null

add   dx,default_IO
mov   cx,20h
xor   ax,ax
loop_null:           ; null all 20 registers 
cmsWrite
inc   ah
loop  loop_null

mov   ax,01C02h ; reset chip 
cmsWrite

mov   ax,01C01h ; enable this chip 
cmsWrite

ret

ENDIF
ENDP


cmsReset        PROC
IFDEF CMS
mov  dx,0
call cmsNull
mov  dx,2
call cmsNull
ret

ENDIF
ENDP

IFDEF CMS
CmsSound        PROC voice_n,freq,octave,amplitudeLeft,amplitudeRight:WORD

; first get port base 
mov   bx,voice_n

IFDEF BEBUG_CMS
cmp bl,0; if channel < 0
jb @no_valid_chan; out of range
cmp bl,11; if channel > 11
ja @no_valid_chan; out of range
ENDIF

mov   dx,default_IO
cmp   bl,06h; check channel num > 5?
jl    @setOctave; yes - set port = port + 2
add   dx,2
@setOctave:
mov   bl,ChanReg[bx]; bx = true channel (0 - 5)
mov   ah,OctavReg[bx]   ; ah = Set octave command
;
;ah now = register
;0,1,6,7=$10
;2,3,8,9=$11
;4,5,10,11=$12
;
;CMS octave regs are write only, so we have to track
;the values in adjoining voices manually

mov   al,ah
xor   ah,ah; ax = set octave cmd (10h - 12h)
mov   di,ax; di = ax
sub   di,010h; di = octave cmd - 10h (0..2 index)
mov   cx,voice_n
cmp   cl,06h
                jl    skip_inc
add   di,3
skip_inc:
mov   ah,al; set ah back to octave cmd

mov   al,CmsOctaveStore[di]
mov   bh,byte ptr octave
test  bl,01h
jnz   @shiftOctave
and   al,0F0h
jmp   @outOctave
@shiftOctave:
and   al,0Fh
mov   cl,4
shl   bh,cl
@outOctave:
or    al,bh
mov   CmsOctaveStore[di],al
cmsWrite; set octave to CMS
@setAmp:
mov   al,byte ptr amplitudeLeft
mov   ah,byte ptr amplitudeRight
;and   al,0Fh
mov   cl,4
shl   ah,cl
or    al,ah
mov   ah,bl
cmsWrite
@setFreq:
mov   al,byte ptr freq
or    ah,08h

IFDEF DEBUG_CMS
cmp   ah,0dh; if set freq cmd > 0dh
ja    @no_valid_chan    ; out of range
ENDIF

cmsWrite
@voiceEnable:
mov   al,14h
inc   dx
out   dx,al
dec   dx

xor   di,di
mov   cx,voice_n
cmp   cl,06h
                jl    skip_inc2
inc   di
skip_inc2:
mov   al,ChanEnableReg[di]
mov   ah,01h
mov   cl,bl
shl   ah,cl
or    al,ah
out   dx,al
mov   ChanEnableReg[di],al
mov   di,voice_n; CMS rev 6.3: remember the frequency register
mov   al,byte ptr freq
mov   CmsLastFreq[di],al
;mov   ax,1C01h ; enable this chip again, cms on 386 bug?
;call  cmsWrite
ret

IFDEF DEBUG_CMS
@no_valid_chan:
mov al,ah
mov ah,0
call IntToAsc; print al
mov al,' '
int 29h
mov al,bl
mov ah,0
call IntToAsc; print bl
mov al,10
int 29h
mov al,13
int 29h
ret
ENDIF

ENDP

;----------------------------------------------------------------------------
;CMS rev 1.0: write the amplitude of one voice only (octave, frequency and
;the channel enable register are left alone). Used for release/envelope
;steps and for CC7/CC11 changes of a sounding note.
;----------------------------------------------------------------------------
CmsAmp          PROC voice_n,amplitudeLeft,amplitudeRight:WORD

mov   bx,voice_n
mov   dx,default_IO
cmp   bl,06h; voices 0-5 = first chip, 6-11 = second chip
jl    @ampChip
add   dx,2
@ampChip:
mov   bl,ChanReg[bx]; bl = channel on its chip (0 - 5) = amplitude register
mov   al,byte ptr amplitudeLeft
mov   ah,byte ptr amplitudeRight
mov   cl,4
shl   ah,cl
or    al,ah; al = right << 4 | left
mov   ah,bl
cmsWrite
ret

ENDP
;----------------------------------------------------------------------------
;CMS rev 3.0: write octave and frequency of one voice only (no amplitude, no
;channel enable). Used for vibrato steps.
;----------------------------------------------------------------------------
CmsFreq         PROC voice_n,freq,octave:WORD

mov   bx,voice_n
mov   dx,default_IO
cmp   bl,06h
jl    @fqChip
add   dx,2
@fqChip:
mov   bl,ChanReg[bx]; bl = channel on its chip (0 - 5)
mov   ah,OctavReg[bx]; ah = set octave command (10h - 12h)
mov   al,ah
xor   ah,ah
mov   di,ax
sub   di,010h
mov   cx,voice_n
cmp   cl,06h
jl    @fqSkip
add   di,3
@fqSkip:
mov   ah,al
mov   al,CmsOctaveStore[di]
mov   bh,byte ptr octave
test  bl,01h
jnz   @fqShift
and   al,0F0h
jmp   @fqOut
@fqShift:
and   al,0Fh
mov   cl,4
shl   bh,cl
@fqOut:
or    al,bh
cmp   al,CmsOctaveStore[di]
je    @fqNoOct; octave unchanged: do not touch the register
mov   CmsOctaveStore[di],al
cmsWrite; octave
@fqNoOct:
mov   di,voice_n
mov   al,byte ptr freq
cmp   al,CmsLastFreq[di]
je    @fqDone; frequency unchanged: do not write it again
mov   CmsLastFreq[di],al
mov   ah,bl
or    ah,08h
cmsWrite; frequency
@fqDone:
ret

ENDP
;----------------------------------------------------------------------------
;CMS rev 6.0: noise drum voice. Sets the noise generator rate of the voice's
;group of three (register 16h, two bits per group), the amplitude, switches
;the tone of the channel off (14h) and its noise on (15h). Shadow copies:
;NoiseParamReg, NoiseEnableReg, ChanEnableReg (one byte per chip).
;----------------------------------------------------------------------------
CmsNoiseOn      PROC voice_n,param,amplitudeLeft,amplitudeRight:WORD

mov   bx,voice_n
xor   di,di
mov   dx,default_IO
cmp   bl,06h
jl    @nnChip
inc   di
add   dx,2
@nnChip:
mov   bl,ChanReg[bx]; bl = channel on its chip (0 - 5)
mov   cl,0
cmp   bl,3
jl    @nnShift
mov   cl,4
@nnShift:
mov   al,3
shl   al,cl
not   al
and   al,NoiseParamReg[di]
mov   ah,byte ptr param
shl   ah,cl
or    al,ah
mov   NoiseParamReg[di],al
mov   ah,16h
cmsWrite; generator rate
mov   al,byte ptr amplitudeLeft
mov   ah,byte ptr amplitudeRight
mov   cl,4
shl   ah,cl
or    al,ah
mov   ah,bl
cmsWrite; amplitude
mov   al,1
mov   cl,bl
shl   al,cl
mov   ch,al; ch = bit of the channel
test  al,ChanEnableReg[di]
jz    @nnToneOff
not   al
and   al,ChanEnableReg[di]
mov   ChanEnableReg[di],al
mov   ah,14h
cmsWrite; tone off
@nnToneOff:
mov   al,NoiseEnableReg[di]
or    al,ch
mov   NoiseEnableReg[di],al
mov   ah,15h
cmsWrite; noise on
ret

ENDP

;----------------------------------------------------------------------------
;CMS rev 6.0: switch the noise of a voice off (tone enable is set again by the
;next CmsSound).
;----------------------------------------------------------------------------
CmsNoiseOff     PROC voice_n:WORD

mov   bx,voice_n
xor   di,di
mov   dx,default_IO
cmp   bl,06h
jl    @nfChip
inc   di
add   dx,2
@nfChip:
mov   bl,ChanReg[bx]
mov   al,1
mov   cl,bl
shl   al,cl
test  al,NoiseEnableReg[di]
jz    @nfDone
not   al
and   al,NoiseEnableReg[di]
mov   NoiseEnableReg[di],al
mov   ah,15h
cmsWrite
@nfDone:
ret

ENDP
ENDIF
