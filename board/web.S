.section .rodata.web,"a"
.global web_begin,web_end
web_begin:
.incbin "board/web.bin"
web_end:
