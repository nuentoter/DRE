      f0:	mov    %rdi,%rax
      f3:	mov    (%rsi),%r9
      f6:	mov    0x8(%rsi),%rdi
      fa:	cmp    %rdi,%r9
      fd:	je     170 <obs_D_a+0x80>
      ff:	push   %rbx
     100:	mov    0x10(%rax),%rbx
     104:	mov    %rcx,%r10
     107:	sub    %r9,%rdi
     10a:	mov    (%rdx),%r11
     10d:	xor    %ecx,%ecx
     10f:	nopl   0x0(%rax,%rax,1)
     114:	data16 cs nopw 0x0(%rax,%rax,1)
     11f:	data16 cs nopw 0x0(%rax,%rax,1)
     12a:	data16 cs nopw 0x0(%rax,%rax,1)
     135:	data16 cs nopw 0x0(%rax,%rax,1)
     140:	mov    (%r9,%rcx,1),%esi
     144:	mov    %rsi,%rax
     147:	mov    (%r11,%rsi,4),%edx
     14b:	add    (%rbx,%rsi,4),%edx
     14e:	add    $0x1,%eax
     151:	movzbl %al,%eax
     154:	add    (%r10,%rax,4),%edx
     158:	mov    %edx,(%r8,%rcx,1)
     15c:	add    $0x4,%rcx
     160:	cmp    %rcx,%rdi
     163:	jne    140 <obs_D_a+0x50>
     165:	pop    %rbx
     166:	ret
     167:	nopw   0x0(%rax,%rax,1)
     170:	ret
     171:	nopl   0x0(%rax)
     175:	data16 cs nopw 0x0(%rax,%rax,1)

