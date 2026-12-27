; AssemblyWindowsDefaultsOrdinalsLib.asm - x64 Assembly DLL

option casemap:none
extern  MessageBoxA:proc

.code

DllMain proc hinstDLL:QWORD, fdwReason:DWORD, lpvReserved:QWORD
    mov     eax, 1         ; TRUE
    ret
DllMain endp

;   void DummyFunctionNoArgVoidRetViaOrdinal()
PUBLIC DummyFunctionNoArgVoidRetViaOrdinal
DummyFunctionNoArgVoidRetViaOrdinal proc frame
    sub     rsp, 28h       ; 20h shadow space + 8 to re-align to 16
    .allocstack 28h
    .endprolog

    xor     rcx, rcx       ; hWnd = NULL
    lea     rdx, message   ; lpText
    lea     r8, caption    ; lpCaption
    xor     r9d, r9d       ; uType = MB_OK
    call    MessageBoxA

    add     rsp, 28h
    ret
DummyFunctionNoArgVoidRetViaOrdinal endp

;   int DummyFunctionSingleArgIntRetViaOrdinal(const char* userMessage)
PUBLIC DummyFunctionSingleArgIntRetViaOrdinal
DummyFunctionSingleArgIntRetViaOrdinal proc frame
    sub     rsp, 28h
    .allocstack 28h
    .endprolog

    mov     rdx, rcx       ; lpText = userMessage
    xor     rcx, rcx       ; hWnd = NULL
    lea     r8, caption
    xor     r9d, r9d
    call    MessageBoxA

    mov     eax, 123       ; return value
    add     rsp, 28h
    ret
DummyFunctionSingleArgIntRetViaOrdinal endp

;   void DummyFunctionMixedArgsVoidRetViaOrdinal(int a, long long b, int c, long long d, int e, long long f)
PUBLIC DummyFunctionMixedArgsVoidRetViaOrdinal
DummyFunctionMixedArgsVoidRetViaOrdinal proc frame
    push    rbx            ; rbx/rsi/rdi are non-volatile: save them
    .pushreg rbx
    push    rsi
    .pushreg rsi
    push    rdi
    .pushreg rdi
    .endprolog

    ; Stack layout after 3 pushes (18h bytes):
    ;   [rsp+18h] return address
    ;   [rsp+20h..3Fh] shadow space
    ;   [rsp+40h] e
    ;   [rsp+48h] f
    mov     eax, ecx                ; a
    mov     rbx, rdx                ; b
    mov     ecx, r8d                ; c
    mov     rdx, r9                 ; d
    mov     esi, dword ptr [rsp+40h] ; e
    mov     rdi, qword ptr [rsp+48h] ; f

    pop     rdi
    pop     rsi
    pop     rbx
    ret
DummyFunctionMixedArgsVoidRetViaOrdinal endp

;   void DummyFunctionMixedArgsVoidRetViaOrdinalCaller()
PUBLIC DummyFunctionMixedArgsVoidRetViaOrdinalCaller
DummyFunctionMixedArgsVoidRetViaOrdinalCaller proc frame
    sub     rsp, 38h       ; 20h shadow + 10h for 2 stack args + 8 to align
    .allocstack 38h
    .endprolog

    mov     qword ptr [rsp+28h], 6   ; arg6
    mov     dword ptr [rsp+20h], 5   ; arg5
    mov     r9,  4                   ; arg4
    mov     r8d, 3                   ; arg3
    mov     edx, 2                   ; arg2
    mov     ecx, 1                   ; arg1
    call    DummyFunctionMixedArgsVoidRetViaOrdinal

    add     rsp, 38h
    ret
DummyFunctionMixedArgsVoidRetViaOrdinalCaller endp

.data
message db "Hello from DLL in x64 assembly!", 0
caption db "Exported Function", 0

end