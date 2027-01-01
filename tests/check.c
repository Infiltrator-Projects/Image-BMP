// SPDX-License-Identifier: GPL-3.0-or-later
#include <infiltratr/file_providers_v1.h>
#include <infiltratr/graphics.h>
#include <assert.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const InfiltratrImageProviderV1 *api;
static int32_t read_at(void *ctx, uint64_t offset, void *data, size_t n) {
    const InfiltratrFileSourceV1 *src=ctx;
    if (offset>src->size_bytes || n>src->size_bytes-offset) abort();
    memcpy(data, (unsigned char *)src[1].context+offset, n);
    return 0;
}
static int32_t cancel(void *ctx,uint64_t done,uint64_t total) {
    (void)ctx; assert(done<=total); return 1;
}
static int read_picture(unsigned char *bytes, size_t n, unsigned **pixels,
                        unsigned *w,unsigned *h,int stop) {
    InfiltratrFileSourceV1 src[2]={{NULL,n,read_at,stop?cancel:NULL},{bytes,0,NULL,NULL}};
    src[0].context=src;
    void *reader=NULL;
    InfiltratrImageInfoV1 info={0};
    int rc=api->probe(src);
    if (rc!=0) return rc;
    rc=api->open(src,&reader,&info);
    if (rc!=0) { assert(!reader); return rc; }
    assert(info.frame_count==1 && reader);
    *w=info.size.width; *h=info.size.height;
    assert(*w && *h && (uint64_t)*w * *h <= 67108864);
    size_t count=(size_t)*w * *h;
    *pixels=calloc(count,4);
    InfiltratrSurface dest={*w,*h,count-1,*pixels};
    assert(*pixels && api->render(reader,&dest)!=0);
    dest.pixel_count=count;
    assert(api->render(reader,&dest)==0);
    unsigned preview[60*34]={0};
    InfiltratrSurface thumb={60,34,60*34,preview};
    assert(api->thumbnail && api->thumbnail(reader,&thumb)==0);
    api->close(reader);
    return 0;
}
#include "cases.h"
int main(int argc,char **argv) {
    assert(argc>=2);
    void *lib=dlopen(argv[1],RTLD_NOW | RTLD_LOCAL);
    if (!lib) { fprintf(stderr,"%s\n",dlerror()); return 1; }
    InfiltratrImageProviderEntryV1 get;
    void *symbol=dlsym(lib,INFILTRATR_IMAGE_PROVIDER_SYMBOL);
    memcpy(&get,&symbol,sizeof get);
    assert(get && infiltratr_image_provider_v1_valid((api=get())));
    FILE *file=fopen(argc>2?argv[2]:fixture,"rb");
    assert(file);
    fseek(file,0,SEEK_END);
    size_t n=ftell(file);
    rewind(file);
    unsigned char *bytes=malloc(n);
    assert(bytes && fread(bytes,1,n,file)==n);
    fclose(file);
    unsigned *p=NULL,w=0,h=0;
    int rc=read_picture(bytes,n,&p,&w,&h,0);
    if (rc!=0) { fprintf(stderr,"%s returned %d\n",api->name,rc); return 1; }
    if (argc>2) {
        fprintf(stderr,"%s %ux%u\n",api->name,w,h);
        assert(fwrite(p,4,(size_t)w*h,stdout)==(size_t)w*h);
    } else {
        assert(w==320 && h==180);
        assert(p[0]!=p[(size_t)w*h-1]);
        assert(read_picture(bytes,n,&p,&w,&h,1)==INFILTRATR_FILE_CANCELLED);
        assert(read_picture(bytes,n/2,&p,&w,&h,0)!=0);
        bytes[4]=0;
        bytes[0]=0;
        assert(read_picture(bytes,n,&p,&w,&h,0)!=0);
        cases();
        printf("%s content probe, render, thumbnail, cancellation and format checks passed\n", api->name);
    }
    free(p);
    free(bytes);
    dlclose(lib);
}
