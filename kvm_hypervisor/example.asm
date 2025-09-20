;mov ah, 0x0
;int 0x1a
;mov dx, 0x3f8
;out dx, al
;mov al, 0x0A   ; ASCII newline
;out dx, al
;int 0x10

;hlt
;jmp 0x7c00

mov al, 0x0
mov ah, 05h
int 10
