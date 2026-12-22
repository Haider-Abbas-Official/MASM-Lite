INCLUDE Irvine32.inc

.code
main PROC
    mov eax, 10
    add eax, 20
    call WriteDec
    call Crlf
    exit
main ENDP
END main
