INCLUDE Irvine32.inc
.code
main PROC
    xor eax, eax
    mov ecx, 5
nextValue:
    add eax, ecx
    loop nextValue
    shl eax, 1
    push eax
    call WriteDec
    call Crlf
    pop eax
    INVOKE ExitProcess, eax
main ENDP
END main
