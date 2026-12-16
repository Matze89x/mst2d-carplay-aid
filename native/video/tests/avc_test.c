#include "dcc_avc.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
    static const uint8_t config[] = {
        1,0x42,0,0x1f,0xff,0xe1, 0,4,0x67,0x42,0,0x1f,
        1, 0,4,0x68,0xce,6,0xe2
    };
    static const uint8_t idr[] = {0,0,0,3,0x65,0x88,0x84, 0,0,0,2,0x06,5};
    static const uint8_t pframe[] = {0,0,0,2,0x41,0x9a};
    static const uint8_t expected_prefix[] = {0,0,0,1,0x67,0x42,0,0x1f,0,0,0,1,0x68,0xce,6,0xe2,0,0,0,1,0x65};
    struct dcc_avc avc;
    uint8_t output[128];
    size_t n;
    int is_idr = 0;
    dcc_avc_init(&avc);
    if (dcc_avc_configure(&avc,config,sizeof(config))) return 1;
    n = dcc_avc_to_annexb(&avc,idr,sizeof(idr),output,sizeof(output),&is_idr);
    if (!n || !is_idr || n != avc.config_length + 13u) return 2;
    if (memcmp(output,expected_prefix,sizeof(expected_prefix))) return 3;
    n = dcc_avc_to_annexb(&avc,pframe,sizeof(pframe),output,sizeof(output),&is_idr);
    if (n != 6u || is_idr || memcmp(output,"\0\0\0\1\x41\x9a",6)) return 4;
    if (dcc_avc_to_annexb(&avc,idr,sizeof(idr)-1u,output,sizeof(output),&is_idr)) return 5;
    if (dcc_avc_to_annexb(&avc,idr,sizeof(idr),output,4,&is_idr)) return 6;
    {   /* a real x264 High 3.1 avcC (ffprobe-verified stream): it ends with the four extension bytes fd f8 f8 00 */
        static const uint8_t high[] = {
            0x01,0x64,0x00,0x1f,0xff,0xe1,0x00,0x1b,0x67,0x64,0x00,0x1f,0xac,0xb2,0x00,0x80,0x18,0xf1,0x12,0xe0,0x22,0x00,0x00,0x03,0x00,
            0x02,0x00,0x00,0x03,0x00,0x64,0x1e,0x30,0x64,0x90,0x01,0x00,0x06,0x68,0xeb,0xc3,0xcb,0x22,0xc0,0xfd,0xf8,0xf8,0x00};
        uint8_t bad[sizeof(high)];
        struct dcc_avc h;
        dcc_avc_init(&h);
        if (dcc_avc_configure(&h,high,sizeof(high)) || h.length_bytes != 4u) return 7;
        memcpy(bad,high,sizeof(high)); bad[sizeof(high)-1u] = 1u;                 /* extension with a SPS-extension count: refused */
        if (!dcc_avc_configure(&h,bad,sizeof(high))) return 8;
        if (!dcc_avc_configure(&h,high,sizeof(high)-1u)) return 9;                 /* truncated extension: refused */
        memcpy(bad,high,sizeof(high)); bad[1] = 0x42;                              /* extension bytes on a non-High profile: refused */
        if (!dcc_avc_configure(&h,bad,sizeof(high))) return 10;
    }
    {   /* the avcC the iPhone sent in the car (beta.23, High 3.1, 41 bytes): the four bytes after the PPS are 02 00 00 00 */
        static const uint8_t iphone[] = {0x01,0x64,0x00,0x1e,0xff,0xe1,0x00,0x16,0x27,0x64,0x00,0x1e,0xac,0x13,0x14,0x50,0x10,0x03,0x1e,0x22,0x59,0xb8,0x08,0x68,0x30,0x36,0x82,0x21,0x19,0x60,0x01,0x00,0x04,0x28,0xee,0x3c,0xb0,0x02,0x00,0x00,0x00};
        struct dcc_avc h;
        uint8_t bad[sizeof(iphone)];
        dcc_avc_init(&h);
        if (dcc_avc_configure(&h,iphone,sizeof(iphone)) || h.length_bytes != 4u) return 11;
        memcpy(bad,iphone,sizeof(iphone)); bad[sizeof(iphone)-1u] = 1u;            /* a SPS-extension count: refused */
        if (!dcc_avc_configure(&h,bad,sizeof(iphone))) return 12;
    }
    {   /* beta.17: the same configuration again is recognised, a different one is not */
        static const uint8_t other_pps[] = {1,0x42,0,0x1f,0xff,0xe1, 0,4,0x67,0x42,0,0x1f, 1, 0,4,0x68,0xce,6,0xe3};
        static const uint8_t other_sps[] = {1,0x42,0,0x1f,0xff,0xe1, 0,4,0x67,0x42,0,0x20, 1, 0,4,0x68,0xce,6,0xe2};
        static const uint8_t two_byte_lengths[] = {1,0x42,0,0x1f,0xfd,0xe1, 0,4,0x67,0x42,0,0x1f, 1, 0,4,0x68,0xce,6,0xe2};
        struct dcc_avc same, changed, blank;
        dcc_avc_init(&same); dcc_avc_init(&changed); dcc_avc_init(&blank);
        if (dcc_avc_configure(&same,config,sizeof(config))) return 11;
        if (!dcc_avc_same_config(&avc,&same)) return 12;                                   /* identical record: same */
        if (dcc_avc_configure(&changed,other_pps,sizeof(other_pps)) || dcc_avc_same_config(&avc,&changed)) return 13;   /* one PPS byte differs */
        if (dcc_avc_configure(&changed,other_sps,sizeof(other_sps)) || dcc_avc_same_config(&avc,&changed)) return 14;   /* one SPS byte differs */
        if (dcc_avc_configure(&changed,two_byte_lengths,sizeof(two_byte_lengths)) || changed.length_bytes != 2u) return 15;
        if (dcc_avc_same_config(&avc,&changed)) return 16;                                 /* same parameter sets, other length size: not the same */
        if (dcc_avc_same_config(&avc,&blank) || dcc_avc_same_config(&blank,&blank)) return 17;   /* a record that was never parsed is never "the same" */
        if (dcc_avc_same_config(NULL,&avc) || dcc_avc_same_config(&avc,NULL)) return 18;
    }
    {   /* beta.17: the size of an access unit is known before it is converted */
        int idr_flag = -1;
        static const uint8_t two_nals[] = {0,0,0,2,0x06,5, 0,0,0,2,0x41,0x9a};
        static const uint8_t zero_nal[] = {0,0,0,0};
        if (dcc_avc_annexb_size(&avc,idr,sizeof(idr),&idr_flag) != avc.config_length + 13u || idr_flag != 1) return 20;
        if (dcc_avc_annexb_size(&avc,pframe,sizeof(pframe),&idr_flag) != 6u || idr_flag != 0) return 21;
        if (dcc_avc_annexb_size(&avc,two_nals,sizeof(two_nals),&idr_flag) != 12u || idr_flag != 0) return 22;
        if (dcc_avc_annexb_size(&avc,idr,sizeof(idr),&idr_flag) != dcc_avc_to_annexb(&avc,idr,sizeof(idr),output,sizeof(output),&is_idr)) return 23;
        idr_flag = 7;
        if (dcc_avc_annexb_size(&avc,idr,sizeof(idr)-1u,&idr_flag) != 0u || idr_flag != 7) return 24;   /* truncated: 0, flag untouched */
        if (dcc_avc_annexb_size(&avc,zero_nal,sizeof(zero_nal),&idr_flag) != 0u) return 25;             /* an empty NAL is malformed */
        if (dcc_avc_annexb_size(&avc,NULL,4,&idr_flag) != 0u || dcc_avc_annexb_size(&avc,pframe,sizeof(pframe),NULL) != 0u) return 26;
        if (dcc_avc_annexb_size(NULL,pframe,sizeof(pframe),&idr_flag) != 0u) return 27;
    }
    {   /* beta.17: the slice type of the first slice, read from the slice header without changing anything */
        static const uint8_t slice_i[]   = {0,0,0,3,0x65,0x88,0x84};                 /* IDR: first_mb 0, slice_type 7 (I) */
        static const uint8_t slice_p[]   = {0,0,0,2,0x41,0x9a};                      /* slice_type 5 (P) */
        static const uint8_t slice_p0[]  = {0,0,0,2,0x41,0xe0};                      /* slice_type 0 (P): first_mb 0 '1', ue(0) '1' */
        static const uint8_t slice_b[]   = {0,0,0,2,0x01,0xa0};                      /* slice_type 1 (B) */
        static const uint8_t slice_b6[]  = {0,0,0,2,0x01,0x9c};                      /* slice_type 6 (B) */
        static const uint8_t slice_sp[]  = {0,0,0,2,0x41,0x90};                      /* slice_type 3 (SP) */
        static const uint8_t slice_si[]  = {0,0,0,2,0x65,0x94};                      /* slice_type 4 (SI) */
        static const uint8_t slice_bad[] = {0,0,0,2,0x41,0x8b};                      /* slice_type 10: not a defined value */
        static const uint8_t only_header[] = {0,0,0,1,0x41};                         /* no slice header bytes at all */
        static const uint8_t zeros_only[]  = {0,0,0,4,0x41,0,0,0};                   /* zeros: no code word that ends */
        static const uint8_t sei_first[] = {0,0,0,2,0x06,5, 0,0,0,2,0x41,0x9a};      /* an SEI in front of the slice: the slice is found */
        static const uint8_t sei_only[]  = {0,0,0,2,0x06,5};                         /* no slice in the access unit */
        static const uint8_t first_mb_big[] = {0,0,0,4,0x41,0x00,0x3f,0xf8};        /* first_mb_in_slice with 10 leading zeros takes 21 bits; the 3 bits left are zeros: slice_type does not fit */
        static const uint8_t two_len_p[] = {0,2,0x41,0x9a};                          /* 2-byte length fields */
        static const uint8_t emulation[] = {0,0,0,5,0x41,0x9a,0x00,0x00,0x03};       /* data behind the slice type holds an emulation prevention byte */
        struct dcc_avc two;
        static const uint8_t two_cfg[] = {1,0x42,0,0x1f,0xfd,0xe1, 0,4,0x67,0x42,0,0x1f, 1, 0,4,0x68,0xce,6,0xe2};
        if (dcc_avc_first_slice_type(&avc,slice_i,sizeof(slice_i)) != 2) return 30;
        if (dcc_avc_first_slice_type(&avc,slice_p,sizeof(slice_p)) != 0) return 31;
        if (dcc_avc_first_slice_type(&avc,slice_p0,sizeof(slice_p0)) != 0) return 32;
        if (dcc_avc_first_slice_type(&avc,slice_b,sizeof(slice_b)) != 1) return 33;
        if (dcc_avc_first_slice_type(&avc,slice_b6,sizeof(slice_b6)) != 1) return 34;
        if (dcc_avc_first_slice_type(&avc,slice_sp,sizeof(slice_sp)) != 3) return 35;
        if (dcc_avc_first_slice_type(&avc,slice_si,sizeof(slice_si)) != 4) return 36;
        if (dcc_avc_first_slice_type(&avc,slice_bad,sizeof(slice_bad)) != -1) return 37;
        if (dcc_avc_first_slice_type(&avc,only_header,sizeof(only_header)) != -1) return 38;
        if (dcc_avc_first_slice_type(&avc,zeros_only,sizeof(zeros_only)) != -1) return 39;
        if (dcc_avc_first_slice_type(&avc,sei_first,sizeof(sei_first)) != 0) return 40;
        if (dcc_avc_first_slice_type(&avc,sei_only,sizeof(sei_only)) != -1) return 41;
        if (dcc_avc_first_slice_type(&avc,first_mb_big,sizeof(first_mb_big)) != -1) return 42;
        if (dcc_avc_first_slice_type(&avc,emulation,sizeof(emulation)) != 0) return 43;
        if (dcc_avc_first_slice_type(&avc,slice_p,sizeof(slice_p)-1u) != -1) return 44;               /* truncated NAL */
        if (dcc_avc_first_slice_type(&avc,NULL,4) != -1 || dcc_avc_first_slice_type(NULL,slice_p,sizeof(slice_p)) != -1) return 45;
        dcc_avc_init(&two);
        if (dcc_avc_configure(&two,two_cfg,sizeof(two_cfg)) || dcc_avc_first_slice_type(&two,two_len_p,sizeof(two_len_p)) != 0) return 46;
        {   /* the access unit that was read is not touched */
            uint8_t copy[sizeof(slice_p)];
            memcpy(copy,slice_p,sizeof(copy));
            if (dcc_avc_first_slice_type(&avc,copy,sizeof(copy)) != 0 || memcmp(copy,slice_p,sizeof(copy))) return 47;
        }
    }
    puts("avcC and AVCC-to-Annex-B checks passed");
    return 0;
}
