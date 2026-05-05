.intel_syntax noprefix
.code32
.text
.globl _YODA_MMX_COPY_ROW
_YODA_MMX_COPY_ROW:
movq mm0, qword ptr [esi]
movq mm1, qword ptr [esi+8]
movq mm2, qword ptr [esi+16]
movq mm3, qword ptr [esi+24]
movq qword ptr [edi], mm0
movq qword ptr [edi+8], mm1
movq qword ptr [edi+16], mm2
movq qword ptr [edi+24], mm3
.globl _YODA_MMX_BLEND0
_YODA_MMX_BLEND0:
movq mm3, qword ptr [ebp+YODA_ZERO_MASK]
movq mm0, qword ptr [esi]
movq mm1, qword ptr [edi]
pcmpeqb mm3, mm0
pand mm1, mm3
por mm1, mm0
movq qword ptr [edi], mm1
.globl _YODA_MMX_BLEND8
_YODA_MMX_BLEND8:
movq mm3, qword ptr [ebp+YODA_ZERO_MASK]
movq mm0, qword ptr [esi+8]
movq mm1, qword ptr [edi+8]
pcmpeqb mm3, mm0
pand mm1, mm3
por mm1, mm0
movq qword ptr [edi+8], mm1
.globl _YODA_MMX_BLEND16
_YODA_MMX_BLEND16:
movq mm3, qword ptr [ebp+YODA_ZERO_MASK]
movq mm0, qword ptr [esi+16]
movq mm1, qword ptr [edi+16]
pcmpeqb mm3, mm0
pand mm1, mm3
por mm1, mm0
movq qword ptr [edi+16], mm1
.globl _YODA_MMX_BLEND24
_YODA_MMX_BLEND24:
movq mm3, qword ptr [ebp+YODA_ZERO_MASK]
movq mm0, qword ptr [esi+24]
movq mm1, qword ptr [edi+24]
pcmpeqb mm3, mm0
pand mm1, mm3
por mm1, mm0
movq qword ptr [edi+24], mm1
.globl _YODA_MMX_EMMS
_YODA_MMX_EMMS:
emms
