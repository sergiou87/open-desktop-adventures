// Origin: fn_004015a0, fn_004016d0
#include "MMX.H"
#include "BMPMMX.H"

void GameBitmapSurface::copyPixels(const unsigned char *source, int width, short height,
                                   short sourceStride, short x, short y)
{
    short bitmapWidth, bitmapHeight;
    extent(&bitmapWidth, &bitmapHeight);

    unsigned char *destRow = pixels + ((long)bitmapWidth * y + x);
    if (height + y - 1 >= bitmapHeight) height = (short)(bitmapHeight - y);
    const unsigned char *sourceRow = source;
    int rowCount = height;
    int sourcePitch = sourceStride;
    int destPitch = bitmapWidth;

    if (gMmxAvailable) {
        __asm {
            pusha
            mov ecx, rowCount
            mov esi, sourceRow
            mov edi, destRow
        CopyMmxRow:
            YODA_MMX_COPY_ROW
            mov eax, sourcePitch
            add esi, eax
            mov eax, destPitch
            add edi, eax
            dec ecx
            jnz CopyMmxRow
            popa
            YODA_MMX_EMMS
        }
        return;
    }

    __asm {
        pusha
        mov ecx, rowCount
        mov esi, sourceRow
        mov edi, destRow
    CopyScalarRow:
        xor ebx, ebx
        mov eax, [ebx+esi]
        mov [ebx+edi], eax
        add ebx, 4
        mov eax, [ebx+esi]
        mov [ebx+edi], eax
        add ebx, 4
        mov eax, [ebx+esi]
        mov [ebx+edi], eax
        add ebx, 4
        mov eax, [ebx+esi]
        mov [ebx+edi], eax
        add ebx, 4
        mov eax, [ebx+esi]
        mov [ebx+edi], eax
        add ebx, 4
        mov eax, [ebx+esi]
        mov [ebx+edi], eax
        add ebx, 4
        mov eax, [ebx+esi]
        mov [ebx+edi], eax
        add ebx, 4
        mov eax, [ebx+esi]
        mov [ebx+edi], eax
        xor eax, eax
        mov ax, sourceStride
        add esi, eax
        xor eax, eax
        mov ax, bitmapWidth
        add edi, eax
        dec ecx
        jnz CopyScalarRow
        popa
    }
}

void GameBitmapSurface::copyTransparent(const unsigned char *source, short sourceStride,
                                        short height, short x, short y,
                                        unsigned char transparentKey)
{
    short bitmapWidth, bitmapHeight;
    extent(&bitmapWidth, &bitmapHeight);

    unsigned char *destRow = pixels + ((long)bitmapWidth * y + x);
    int copyWidth = (sourceStride + x - 1 >= bitmapWidth) ? bitmapWidth - x : sourceStride;
    if (height + y - 1 >= bitmapHeight) height = (short)(bitmapHeight - y);
    const unsigned char *sourceRow = source;
    int rowCount = height;
    volatile __int64 zeroMask = 0;

    if (gMmxAvailable) {
        __asm {
            pusha
            mov ecx, rowCount
            mov esi, sourceRow
            mov edi, destRow
        BlendMmxRow:
            YODA_MMX_BLEND0
            YODA_MMX_BLEND8
            YODA_MMX_BLEND16
            YODA_MMX_BLEND24
            xor eax, eax
            mov ax, sourceStride
            add esi, eax
            xor eax, eax
            mov ax, bitmapWidth
            add edi, eax
            dec ecx
            jnz BlendMmxRow
            popa
            YODA_MMX_EMMS
        }
        return;
    }

    __asm {
        pusha
        mov ecx, rowCount
        mov esi, sourceRow
        mov edi, destRow
    BlendScalarRow:
        xor ebx, ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel01
        mov [ebx+edi], al
    Pixel01:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel02
        mov [ebx+edi], al
    Pixel02:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel03
        mov [ebx+edi], al
    Pixel03:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel04
        mov [ebx+edi], al
    Pixel04:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel05
        mov [ebx+edi], al
    Pixel05:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel06
        mov [ebx+edi], al
    Pixel06:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel07
        mov [ebx+edi], al
    Pixel07:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel08
        mov [ebx+edi], al
    Pixel08:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel09
        mov [ebx+edi], al
    Pixel09:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel10
        mov [ebx+edi], al
    Pixel10:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel11
        mov [ebx+edi], al
    Pixel11:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel12
        mov [ebx+edi], al
    Pixel12:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel13
        mov [ebx+edi], al
    Pixel13:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel14
        mov [ebx+edi], al
    Pixel14:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel15
        mov [ebx+edi], al
    Pixel15:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel16
        mov [ebx+edi], al
    Pixel16:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel17
        mov [ebx+edi], al
    Pixel17:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel18
        mov [ebx+edi], al
    Pixel18:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel19
        mov [ebx+edi], al
    Pixel19:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel20
        mov [ebx+edi], al
    Pixel20:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel21
        mov [ebx+edi], al
    Pixel21:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel22
        mov [ebx+edi], al
    Pixel22:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel23
        mov [ebx+edi], al
    Pixel23:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel24
        mov [ebx+edi], al
    Pixel24:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel25
        mov [ebx+edi], al
    Pixel25:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel26
        mov [ebx+edi], al
    Pixel26:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel27
        mov [ebx+edi], al
    Pixel27:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel28
        mov [ebx+edi], al
    Pixel28:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel29
        mov [ebx+edi], al
    Pixel29:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel30
        mov [ebx+edi], al
    Pixel30:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel31
        mov [ebx+edi], al
    Pixel31:
        inc ebx
        mov al, [ebx+esi]
        cmp al, transparentKey
        jz Pixel32
        mov [ebx+edi], al
    Pixel32:
        xor eax, eax
        mov ax, sourceStride
        add esi, eax
        xor eax, eax
        mov ax, bitmapWidth
        add edi, eax
        dec ecx
        jnz BlendScalarRow
        popa
    }
}
