INCLUDE Irvine32.inc
.code
main PROC
    ; Add 5 + 4 + 3 + 2 + 1
    xor eax, eax
    mov ecx, 5
again:
    add eax, ecx
    loop again
    call WriteDec
    call Crlf
    exit
main ENDP
END main
