; DummyFunctions.asm - x64 Assembly DLL

option casemap:none
extern  MessageBoxA:proc
extern  ExitProcess:proc

.code

DllMain proc hinstDLL:QWORD, fdwReason:DWORD, lpvReserved:QWORD
    mov     eax, 1         ; TRUE
    ret
DllMain endp

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;Exported function
;   void DummyFunctionNoArgVoidRet()
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

PUBLIC DummyFunctionNoArgVoidRet
DummyFunctionNoArgVoidRet:
    sub     rsp, 28h       ; Shadow space
    xor     rcx, rcx       ; hWnd = NULL
    lea     rdx, message   ; lpText
    lea     r8, caption    ; lpCaption
    xor     r9d, r9d       ; uType = MB_OK
    call    MessageBoxA
    add     rsp, 28h
    ret

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;Exported function
;   int DummyFunctionSingleArgIntRet(const char* userMessage)
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

PUBLIC DummyFunctionSingleArgIntRet
DummyFunctionSingleArgIntRet:
    sub     rsp, 28h       ; Shadow space for Win64 calling convention
    ; RCX = userMessage (1st parameter)
    mov     rdx, rcx       ; lpText = userMessage
    xor     rcx, rcx       ; hWnd = NULL
    lea     r8, caption    ; lpCaption = "Exported Function"
    xor     r9d, r9d       ; uType = MB_OK
    call    MessageBoxA
    add     rsp, 28h
    mov     eax, 123       ; return value
    ret

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;Exported function
;   void DummyFunctionMixedArgsVoidRet(int a, long long b, int c, long long d, int e, long long f)
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

PUBLIC DummyFunctionMixedArgsVoidRet
DummyFunctionMixedArgsVoidRet:
    ;arg e  [rsp+28h]
    ;arg f  [rsp+30h]
    mov  qword ptr [rsp+20h], r9   ; arg4
    mov  dword ptr [rsp+18h], r8d  ; arg3
    mov  qword ptr [rsp+10h], rdx  ; arg2
    mov  dword ptr [rsp+8h], ecx   ; arg1
    ;ret address is at [rsp+0h]

    push rbp ;adds qword to stack so rsp add 8h
    mov  rbp, rsp

    ; register args
    mov  eax, ecx        ; a (32-bit)
    mov  rbx, rdx        ; b (64-bit)
    mov  ecx, r8d        ; c (32-bit)
    mov  rdx, r9         ; d (64-bit)

    ; stack args
    mov  esi, [rbp+30h]  ; e (32-bit, passed in 64-bit slot)
    mov  rdi, [rbp+38h]  ; f (64-bit)

    pop  rbp
    ret

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;Exported function
;   void DummyFunctionMixedArgsVoidRetCaller()
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

PUBLIC DummyFunctionMixedArgsVoidRetCaller
DummyFunctionMixedArgsVoidRetCaller:
    sub  rsp, 38h            ; 20h shadow + 10h stack + alignment

    mov  qword ptr [rsp+28h], 6   ; arg6
    mov  dword ptr [rsp+20h], 5   ; arg5
    mov  r9,  4              ; arg4
    mov  r8d, 3              ; arg3
    mov  edx, 2              ; arg2
    mov  ecx, 1              ; arg1

    call DummyFunctionMixedArgsVoidRet ;rsp + 8 must be 16-byte aligned.
    add  rsp, 38h
    ret

.data
message db "Hello from DLL in x64 assembly!", 0
caption db "Exported Function", 0
null    dq 0

end
