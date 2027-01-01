// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace {
constexpr size_t probe_bytes=54, format_limit=max_input;
static u32 le16(const u8 *p) { return p[0] | u32(p[1])<<8; }
static u32 le32(const u8 *p) { return le16(p) | le16(p+2)<<16; }
static bool matches(const u8 *p, size_t n) {
    if (n < 26 || p[0]!='B' || p[1]!='M') return false;
    u32 dib=le32(p+14);
    switch (dib) {
        case 12: case 40: case 52: case 56: case 64: case 108: case 124: break;
        default: return false;
    }
    return le32(p+10)>=14+dib && (dib==12 ? le16(p+22)==1 : n>=54 && le16(p+26)==1);
}
struct Channel {
    u32 mask=0, shift=0, peak=0;
    bool init(u32 bits, u32 depth, u32 &used) {
        if (!bits || (bits & used) || (depth<32 && bits>>depth)) return false;
        mask=bits; used|=bits;
        while (!(bits&1)) { ++shift; bits>>=1; }
        peak=bits;
        return !(peak&(peak+1));
    }
    u32 get(u32 pixel) const {
        if (!mask) return 255;
        return u32((u64((pixel&mask)>>shift)*255+peak/2)/peak);
    }
};
struct Bitmap {
    u32 palette[256]{}, colors=0;
    Channel red,green,blue,alpha;
    int runs(Picture &im, const u8 *src, size_t n, bool four) const {
        u32 x=0,row=0;
        for (size_t i=0;i<size_t(im.w)*im.h;++i) im.pixels[i]=palette[0];
        while (n>=2) {
            const unsigned count=src[0], value=src[1];
            src+=2; n-=2;
            if (!count) {
                if (value==1) return OK;
                if (row>=im.h) return BAD;
                if (!value) { x=0; ++row; continue; }
                if (value==2) {
                    if (n<2 || src[0]>im.w-x || src[1]>=im.h-row) return BAD;
                    x+=src[0]; row+=src[1]; src+=2; n-=2; continue;
                }
            }
            unsigned length=count ? count : value;
            if (row>=im.h || length>im.w-x) return BAD;
            size_t bytes=count ? 0 : (four ? (length+1)/2 : length);
            bytes+=bytes&1;
            if (bytes>n) return BAD;
            auto *dst=im.pixels+size_t(im.h-1-row)*im.w+x;
            for (unsigned k=0;k<length;++k) {
                u32 index=count ? value : src[four ? k/2 : k];
                if (four) index=(index>>(4-4*(k&1)))&15;
                if (index>=colors) return BAD;
                dst[k]=palette[index];
            }
            x+=length; src+=bytes; n-=bytes;
        }
        return BAD;
    }
    int read(const u8 *p,size_t n,Picture &im) {
        if (!matches(p,n)) return BAD;
        const u32 size=le32(p+2), offset=le32(p+10), dib=le32(p+14);
        if (size) {
            if (size>n) return BAD;
            n=size;
        }
        if (offset>n || 14+dib>offset) return BAD;
        bool core=dib==12;
        const u32 width=core?le16(p+18):le32(p+18);
        const u32 raw_h=core?le16(p+20):le32(p+22);
        const bool top=raw_h>>31;
        const u32 height=top?0u-raw_h:raw_h;
        const u32 bpp=le16(p+(core?24:28));
        const u32 mode=core?0:le32(p+30);
        const u32 declared=core?0:le32(p+34);
        if (!width || !height || width>65535 || height>65535 || u64(width)*height>max_pixels) return LIMIT;
        if (declared>n-offset) return BAD;
        if (bpp!=1 && bpp!=2 && bpp!=4 && bpp!=8 && bpp!=16 && bpp!=24 && bpp!=32)
            return UNAVAILABLE;
        const bool rle=mode==1 || mode==2;
        const bool fields=mode==3 || mode==6;
        if ((rle && (top || bpp!=(mode==1?8u:4u))) ||
            (fields && (dib==64 || (bpp!=16 && bpp!=32))) ||
            (mode && !rle && !fields)) return UNAVAILABLE;
        const u32 stride=((width*bpp+31)/32)*4;
        if (!rle && (height>(n-offset)/stride || (declared && height>declared/stride))) return BAD;
        if (bpp<=8) {
            colors=core?0:le32(p+46);
            if (!colors) colors=1u<<bpp;
            const size_t entry=core?3:4;
            if (colors>(1u<<bpp) || colors>(offset-14-dib)/entry) return BAD;
            for (u32 i=0;i<colors;++i) {
                const u8 *c=p+14+dib+entry*i;
                palette[i]=argb(255,c[2],c[1],c[0]);
            }
        }
        if (bpp==16 || bpp==32) {
            const bool fourth=fields && (mode==6 || (dib>=56 && dib!=64));
            if (fields && (offset<(fourth?70u:66u) || (mode==6 && dib==52))) return BAD;
            u32 used=0;
            if (!red.init(fields?le32(p+54):bpp==16?0x7c00:0xff0000,bpp,used) ||
                !green.init(fields?le32(p+58):bpp==16?0x3e0:0xff00,bpp,used) ||
                !blue.init(fields?le32(p+62):bpp==16?0x1f:0xff,bpp,used)) return BAD;
            if (fourth && (mode==6 || le32(p+66)) && !alpha.init(le32(p+66),bpp,used)) return BAD;
        }
        int rc=im.allocate(width,height);
        if (rc!=OK) return rc;
        im.depth=8; im.alpha=alpha.mask!=0;
        if (rle) return runs(im,p+offset,declared?declared:n-offset,mode==2);
        for (u32 y=0;y<height;++y) {
            const u8 *line=p+offset+size_t(top?y:height-1-y)*stride;
            auto *dst=im.pixels+size_t(y)*width;
            for (u32 x=0;x<width;++x) {
                if (bpp<=8) {
                    u32 index=(line[x*bpp/8]>>(8-bpp-(x*bpp%8)))&((1u<<bpp)-1);
                    if (index>=colors) return BAD;
                    dst[x]=palette[index];
                } else if (bpp==24) {
                    const u8 *c=line+3*x;
                    dst[x]=argb(255,c[2],c[1],c[0]);
                } else {
                    u32 v=bpp==16?le16(line+2*x):le32(line+4*x);
                    dst[x]=argb(alpha.get(v),red.get(v),green.get(v),blue.get(v));
                }
            }
        }
        return OK;
    }
};
static int decode(const u8 *p,size_t n,Picture &im) { return Bitmap{}.read(p,n,im); }
}
