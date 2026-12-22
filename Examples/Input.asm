INCLUDE Irvine32.inc
.data
    prompt BYTE "Enter a number: ",0
    result BYTE "Double: ",0
.code
main PROC
    mov edx, OFFSET prompt
    call WriteString
    call ReadInt
    push eax
    mov edx, OFFSET result
    call WriteString
    pop eax
    add eax, eax
    call WriteInt
    call Crlf
    exit
main ENDP
END main
