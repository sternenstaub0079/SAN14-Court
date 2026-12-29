; Windows x64. Only reached after CE has decided to apply an absence penalty.
; Both callers provide shadow space. All live inputs other than the dividend
; are held in nonvolatile registers or already spilled by the game.
option casemap:none
EXTERN CourtMarchValue:PROC
EXTERN CourtHanDevelopment:PROC
EXTERN CourtHanOrder:PROC
EXTERN CourtPriorityValue:PROC
EXTERN CourtPayPair:PROC
EXTERN CourtScoutPair:PROC
.code
; Both candidate comparators retain the person pointers across the two reads.
; Pass the original row through unchanged for any non-court fallback.
CourtCandidateLeft PROC
    mov rdx,rsi
    jmp CourtPriorityValue
CourtCandidateLeft ENDP
CourtCandidateRight PROC
    mov rdx,rbp
    jmp CourtPriorityValue
CourtCandidateRight ENDP
IFDEF COURT_FIXTURE
CourtCandidateFixture PROC FRAME
    push rsi
    .pushreg rsi
    push rbp
    .pushreg rbp
    sub rsp,28h
    .allocstack 28h
    .endprolog
    mov rsi,rdx
    mov rbp,r8
    test r9d,r9d
    jnz rightSide
    call CourtCandidateLeft
    jmp finishedSide
rightSide:
    call CourtCandidateRight
finishedSide:
    add rsp,28h
    pop rbp
    pop rsi
    ret
CourtCandidateFixture ENDP
ENDIF

; CE passes (person, 2Eh) to the normal trait evaluator and keeps the salary in EDI.
CourtPayGate PROC FRAME
    sub rsp,28h
    .allocstack 28h
    .endprolog
    mov r8d,edi
    call CourtPayPair
    mov rdi,rax
    shr rdi,32
    add rsp,28h
    ret
CourtPayGate ENDP
; Only reached on the success branch. Both the result log and award use the
; saved copy at caller RSP+118h. The failure path has its own stock calculation.
CourtScoutGate PROC FRAME
    sub rsp,28h
    .allocstack 28h
    .endprolog
    mov rdx,r12
    mov r8d,r14d
    call CourtScoutPair
    mov r14,rax
    shr r14,32
    mov dword ptr [rsp+148h],r14d
    add rsp,28h
    ret
CourtScoutGate ENDP
IFDEF COURT_FIXTURE
CourtPayFixture PROC FRAME
    push rdi
    .pushreg rdi
    sub rsp,20h
    .allocstack 20h
    .endprolog
    mov edi,r8d
    call CourtPayGate
    mov eax,eax
    shl rdi,32
    or rax,rdi
    add rsp,20h
    pop rdi
    ret
CourtPayFixture ENDP
CourtScoutFixture PROC FRAME
    push r12
    .pushreg r12
    push r14
    .pushreg r14
    sub rsp,128h
    .allocstack 128h
    .endprolog
    mov r12,rdx
    mov r14d,r8d
    mov dword ptr [rsp+118h],-1
    call CourtScoutGate
    cmp dword ptr [rsp+118h],r14d
    jne mismatch
    mov eax,eax
    shl r14,32
    or rax,r14
    jmp doneScout
mismatch:
    xor eax,eax
doneScout:
    add rsp,128h
    pop r14
    pop r12
    ret
CourtScoutFixture ENDP
ENDIF
CourtDevGate PROC
    mov r9d,r12d             ; game's current absence divisor
    mov r8d,ebx              ; scaled ability before absence
    mov rdx,rdi              ; assigned person
    mov rcx,r13              ; region
    jmp CourtHanDevelopment
CourtDevGate ENDP
CourtOrderGate PROC
    mov r8d,ecx              ; scaled leadership before absence
    mov rdx,rbp
    mov rcx,r13
    jmp CourtHanOrder
CourtOrderGate ENDP
IFDEF COURT_FIXTURE
; Exercise the same bridges with simulated CE register assignments.
CourtDevFixture PROC FRAME
    push r13
    .pushreg r13
    push rdi
    .pushreg rdi
    push rbx
    .pushreg rbx
    push r12
    .pushreg r12
    sub rsp,28h
    .allocstack 28h
    .endprolog
    mov r13,rcx
    mov rdi,rdx
    mov ebx,r8d
    mov r12d,r9d
    call CourtDevGate
    add rsp,28h
    pop r12
    pop rbx
    pop rdi
    pop r13
    ret
CourtDevFixture ENDP
CourtOrderFixture PROC FRAME
    push r13
    .pushreg r13
    push rbp
    .pushreg rbp
    sub rsp,28h
    .allocstack 28h
    .endprolog
    mov r13,rcx
    mov rbp,rdx
    mov ecx,r8d
    mov eax,ecx
    cdq
    call CourtOrderGate
    add rsp,28h
    pop rbp
    pop r13
    ret
CourtOrderFixture ENDP
ENDIF
; CE KO normal mobility exit. RDI = unit, XMM6 = computed speed.
; The original routine's aligned save slot is 2D0h from its own RSP.
; Leave its caller and the weather mod's entry point untouched.
CourtMarchGate PROC FRAME
    sub rsp,28h
    .allocstack 28h
    .endprolog
    mov rcx,rdi
    movaps xmm1,xmm6
    call CourtMarchValue
    movaps xmm6,xmmword ptr [rsp+300h]
    add rsp,28h
    ret
CourtMarchGate ENDP

IFDEF COURT_FIXTURE
CourtMarchFixture PROC FRAME
    push rdi
    .pushreg rdi
    sub rsp,2E0h
    .allocstack 2E0h
    movaps xmmword ptr [rsp+2D0h],xmm6
    .savexmm128 xmm6,2D0h
    .endprolog
    mov rdi,rcx
    movaps xmm6,xmm1
    call CourtMarchGate
    add rsp,2E0h
    pop rdi
    ret
CourtMarchFixture ENDP
ENDIF

END
