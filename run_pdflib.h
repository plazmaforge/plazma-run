#include <stdlib.h>

#include <string.h>

#define LIB_PDF_DEBUG    1
//#define LIB_PDF_DEBUG_LL 1
#define LIB_PDF_ERROR    1

#ifdef WIN32
#include <windows.h>
#else
#include <unistd.h>       // getuid (user_name, user_home), getcwd (current_dir), macos:confstr (tmp_dir)
#include <sys/utsname.h>  // os_name, os_version
#include <pwd.h>          // getpwuid (user_name, user_home)
#include <limits.h>       // PATH_MAX
#endif

#include "iolib.h"
#include "run_doclib.h"

#include "intlib.h"
#include "unimap.h"
#include "enclib.h"
#include "fontlib.h"

#define LIB_PDF_ENCODING               NULL
#define LIB_PDF_TITLE                  NULL
#define LIB_PDF_UNIT                   "pt"
#define LIB_PDF_MARGIN                 "72"                 // 72 pt = 1 inch
#define LIB_PDF_FONT_NAME              "Helvetica"
#define LIB_PDF_FONT_STYLE             LIB_DOC_FONT_STYLE
#define LIB_PDF_FONT_WEIGHT            LIB_DOC_FONT_WEIGHT
#define LIB_PDF_FONT_SIZE              "12"                 // 12 pt

#define LIB_PDF_FONT_WIDTHS_TYPE_NONE  0  // None
#define LIB_PDF_FONT_WIDTHS_TYPE_INT   1  // PDF documnt
#define LIB_PDF_FONT_WIDTHS_TYPE_EXT   2  // External file
#define LIB_PDF_FONT_WIDTHS_TYPE_FONT  3  // Font file
#define LIB_PDF_FONT_WIDTHS_TYPE_DEF   LIB_PDF_FONT_WIDTHS_TYPE_EXT

#define LIB_PDF_FONT_CMAP_TYPE_NONE    0  // None
#define LIB_PDF_FONT_CMAP_TYPE_INT     1  // CMAP in PDF documnt   (internal)
#define LIB_PDF_FONT_CMAP_TYPE_PREDEF  11 // CMAP in PDF documnt   (internal and predefined: 256 only)
#define LIB_PDF_FONT_CMAP_TYPE_EXT     2  // CMAP in External file (external)
#define LIB_PDF_FONT_CMAP_TYPE_FONT    3  // CMAP in Font file     (external and font file)
#define LIB_PDF_FONT_CMAP_TYPE_DEF     LIB_PDF_FONT_CMAP_TYPE_NONE

static const int helvetica[] = {
0, 750, 750, 750, 750, 750, 750, 750, 750, 0, 0, 750, 861, 0, 750, 750,
750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750,
277, 278, 355, 555, 555, 889, 666, 190, 333, 333, 389, 584, 277, 333, 277, 277,
555, 555, 555, 555, 555, 555, 555, 555, 555, 555, 277, 277, 584, 584, 584, 555,
1015, 666, 666, 722, 722, 666, 610, 777, 722, 277, 500, 666, 555, 833, 722, 777,
666, 777, 722, 666, 610, 722, 666, 943, 667, 667, 610, 277, 277, 277, 470, 555,
333, 555, 555, 500, 555, 555, 277, 555, 555, 222, 222, 500, 222, 834, 555, 555,
555, 555, 333, 500, 277, 555, 499, 720, 498, 500, 500, 334, 260, 334, 584, 500,

750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750,
750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750,
277, 333, 555, 555, 555, 555, 260, 555, 333, 736, 370, 555, 584, 333, 736, 552,
400, 549, 333, 333, 333, 575, 537, 333, 333, 333, 365, 555, 834, 834, 834, 610,
666, 666, 666, 666, 666, 666, 1000, 722, 666, 666, 666, 666, 277, 277, 277, 277,
722, 722, 777, 777, 777, 777, 777, 584, 777, 722, 722, 722, 722, 667, 666, 610,
555, 555, 555, 555, 555, 555, 889, 500, 555, 555, 555, 555, 276, 276, 276, 276,
555, 555, 555, 555, 555, 555, 555, 549, 610, 555, 555, 555, 555, 500, 555, 500
};

static const int helvetica_cp1251[] = {
0, 750, 750, 750, 750, 750, 750, 750, 750, 0, 0, 750, 861, 0, 750, 750,
750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750, 750,
277, 278, 355, 555, 555, 889, 666, 190, 333, 333, 389, 584, 277, 333, 277, 277,
555, 555, 555, 555, 555, 555, 555, 555, 555, 555, 277, 277, 584, 584, 584, 555,
1015, 666, 666, 722, 722, 666, 610, 777, 722, 277, 500, 666, 555, 833, 722, 777,
666, 777, 722, 666, 610, 722, 666, 943, 667, 667, 610, 277, 277, 277, 470, 555,
333, 555, 555, 500, 555, 555, 277, 555, 555, 222, 222, 500, 222, 834, 555, 555,
555, 555, 333, 500, 277, 555, 499, 720, 498, 500, 500, 334, 260, 334, 584, 500,

865, 541, 222, 365, 333, 1000, 555, 555, 555, 1000, 1057, 333, 1010, 582, 854, 719,
555, 222, 222, 333, 333, 350, 555, 1000, 750, 1000, 906, 333, 812, 437, 555, 552,
277, 635, 500, 500, 555, 489, 260, 555, 666, 736, 719, 555, 584, 333, 736, 277,
400, 549, 277, 222, 410, 575, 537, 333, 555, 1072, 510, 555, 222, 666, 500, 276,
666, 656, 666, 541, 677, 666, 923, 604, 719, 719, 582, 656, 833, 722, 777, 719,
666, 722, 610, 635, 760, 667, 740, 666, 916, 937, 791, 885, 656, 719, 1010, 722,
555, 572, 531, 365, 583, 555, 669, 458, 558, 558, 437, 583, 687, 552, 555, 541,
555, 500, 458, 500, 822, 498, 572, 520, 802, 822, 625, 719, 520, 510, 750, 541
};

static const int times[] = {
933, 933, 933, 933, 933, 933, 933, 933, 933, 0, 0, 933, 933, 0, 933, 933,
933, 933, 933, 933, 933, 933, 933, 933, 933, 933, 933, 933, 933, 933, 933, 933,
300, 400, 490, 600, 600, 1000, 935, 216, 400, 400, 600, 677, 300, 400, 300, 333,
600, 600, 600, 600, 600, 600, 600, 600, 600, 600, 333, 333, 677, 677, 677, 532,
1105, 867, 800, 800, 867, 733, 667, 867, 867, 400, 467, 867, 733, 1067, 867, 867,
667, 867, 800, 667, 733, 867, 867, 1133, 867, 867, 733, 399, 333, 401, 563, 600,
400, 533, 600, 533, 600, 533, 400, 600, 600, 333, 334, 600, 333, 933, 600, 600,
600, 600, 400, 467, 333, 600, 600, 867, 600, 602, 533, 576, 239, 576, 649, 933,

933, 933, 933, 933, 933, 933, 933, 933, 933, 933, 933, 933, 933, 933, 933, 933,
933, 933, 933, 933, 933, 933, 933, 933, 933, 933, 933, 933, 933, 933, 933, 933,
300, 400, 600, 600, 600, 600, 239, 600, 399, 912, 331, 600, 677, 400, 912, 600,
480, 659, 360, 360, 400, 691, 544, 400, 400, 360, 373, 600, 900, 900, 900, 533,
867, 867, 867, 867, 867, 867, 1067, 800, 733, 733, 733, 733, 400, 400, 400, 400,
867, 867, 867, 867, 867, 867, 867, 677, 867, 867, 867, 867, 867, 867, 667, 600,
533, 533, 533, 533, 533, 533, 800, 533, 533, 533, 533, 533, 333, 333, 333, 333,
600, 600, 600, 600, 600, 600, 600, 659, 600, 600, 600, 600, 600, 602, 601, 602
};

static const int times_cp1251[] = {
777, 777, 777, 777, 777, 777, 777, 777, 777, 0, 0, 777, 777, 0, 777, 777,
777, 777, 777, 777, 777, 777, 777, 777, 777, 777, 777, 777, 777, 777, 777, 777,
250, 333, 408, 500, 500, 833, 779, 180, 333, 333, 500, 564, 250, 333, 250, 277,
500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 277, 277, 564, 564, 564, 443,
920, 722, 666, 666, 722, 610, 555, 722, 722, 333, 389, 722, 610, 889, 722, 722,
555, 722, 666, 555, 610, 722, 722, 944, 722, 722, 610, 332, 277, 334, 469, 500,
333, 444, 500, 444, 500, 444, 333, 500, 500, 277, 278, 500, 277, 777, 500, 500,
500, 500, 333, 389, 277, 500, 500, 722, 500, 501, 444, 480, 199, 480, 540, 777,
751, 578, 333, 410, 445, 1000, 500, 500, 500, 1000, 871, 333, 871, 666, 740, 722,
483, 333, 333, 445, 444, 350, 500, 1000, 777, 980, 726, 333, 723, 485, 500, 535,
250, 708, 500, 389, 500, 450, 199, 500, 610, 760, 660, 500, 564, 333, 760, 333,
400, 549, 333, 277, 350, 575, 453, 333, 444, 954, 429, 500, 278, 555, 389, 277,
722, 574, 666, 578, 682, 610, 895, 500, 722, 722, 666, 678, 889, 722, 722, 722,
555, 666, 610, 708, 790, 722, 722, 650, 1009, 1009, 705, 871, 574, 660, 1027, 666,
444, 509, 472, 410, 509, 444, 690, 395, 535, 535, 485, 499, 632, 535, 500, 535,
500, 444, 436, 501, 648, 500, 535, 503, 770, 770, 517, 671, 455, 429, 746, 460
};

/**
 * PDF Config
 */
typedef struct run_pdf_config_t {
    RUN_DOC_CONFIG
    bool use_unicode;
    int font_widths_type;
    int font_cmap_type;
    bool use_font_embedded;
    const char* font_file_name;
} run_pdf_config_t;

/**
 * PDF Context
 */
typedef struct run_pdf_context_t {
    RUN_DOC_CONTEXT

    //bool verbose;
    const char* pdf_version;
    const char* pdf_encoding;

    int page_width;
    int page_height;

    int content_width;
    int content_height;
    int line_page;
    int body_width;              // width in 1/1000 pt

    bool use_unicode;
    bool use_break_line;         // Use break line       : when (line_width > body_width)
    bool use_font_cmap;          // Use CMap
    bool use_font_cmap_predef;   // Use CMap predef mode

    const char* font_subtype;
    int font_widths_type;
    int font_cmap_type;

    bool use_font_embedded;
    bool use_font_resolver;      // Use font resolver
    bool use_font_force;         // Force font embedded
    bool use_font_file;
    bool use_font_descriptor;
 
    const char* font_file_name;
    const int* font_widths;

    char* font_data;
    size_t font_data_size;

} run_pdf_context_t;

typedef struct lib_font_info_t {
    const char* family;
    const char* name;
    bool bold;
    bool italic;
} lib_font_info_t;

typedef struct lib_pdf_char_t {
    uint8_t  icode; // inp code
    uint32_t ucode; // uni code
    uint16_t idx;   // index
    int width;      // char width
    bool is_predef;
} lib_pdf_char_t;

typedef struct lib_pdf_cmap_t {
    lib_pdf_char_t* buf;
    int size;        // CMap size
    int capacity;    // CMap capacity
    int idx;         // CMap index
    int carr_idx;    // CMap array index
    int gap;         // CMap gap index
    int start;       // CMap start index
    bool use_predef; // Use predefined mode
} lib_pdf_cmap_t;

typedef struct lib_pdf_line_t {
    lib_pdf_char_t* buf;
    int width;
    int len;
    int pos2;
    int len2;
    bool flush;

} lib_pdf_line_t;

// The 14 Standard PDF Fonts:
//
// - Courier (Standard, Bold, Oblique, BoldOblique)
// - Helvetica (Standard, Bold, Oblique, BoldOblique)
// - Times (Roman, Bold, Italic, BoldItalic)
// - Symbol
// - ZapfDingbats 

static const lib_font_info_t lib_fonts[] = {
    {"Courier", "Courier", false, false},
    {"Courier", "Courier-Bold", true, false},
    {"Courier", "Courier-Oblique", false, true},
    {"Courier", "Courier-BoldOblique", true, true},

    {"Helvetica", "Helvetica", false, false},
    {"Helvetica", "Helvetica-Bold", true, false},
    {"Helvetica", "Helvetica-Oblique", false, true},
    {"Helvetica", "Helvetica-BoldOblique", true, true},

    {"Times", "Times", false, false},
    {"Times", "Times-Bold", true, false},
    {"Times", "Times-Italic", false, true},
    {"Times", "Times-BoldItalic", true, true},

    {"Symbol", "Symbol", false, false},
    {"ZapfDingbats", "ZapfDingbats", false, false}

};

static const char* lib_get_font_family(const char* name);

static size_t lib_get_fonts_size();

static lib_font_info_t lib_get_font_info(lib_font_t* font);

////

static int lib_to_pt(const char* value);

static int _line_init(lib_pdf_line_t* line);

static int _cmap_init(lib_pdf_cmap_t* cmap);

static int _cmap_predef(run_pdf_context_t* ctx, lib_pdf_cmap_t* cmap);

static void _cmap_dump(lib_pdf_cmap_t* cmap);

static int _cmap_get_width(run_pdf_context_t* ctx, lib_pdf_cmap_t* cmap, lib_pdf_char_t* c);

////

static int lib_pdf_document(run_pdf_context_t* ctx);

static int lib_pdf_head(run_pdf_context_t* ctx);

static int lib_pdf_margin(run_pdf_context_t* ctx);

static int lib_pdf_font(run_pdf_context_t* ctx);

int lib_pdf_body(run_pdf_context_t* ctx);


static const char* lib_pdf_unitdef(const char* value) {
    return lib_is_digit(value) ? LIB_PDF_UNIT : "";
}

static int lib_pdf_init(run_pdf_config_t* cnf) {
    if (!cnf) {
        return 1;
    }
    cnf->use_unicode       = false;
    cnf->font_widths_type  = LIB_PDF_FONT_WIDTHS_TYPE_DEF;
    cnf->font_cmap_type    = LIB_PDF_FONT_CMAP_TYPE_DEF;
    cnf->use_font_embedded = false;
    cnf->font_file_name    = NULL;

    return lib_doc_config_init((run_doc_config_t*) cnf);
}

static int lib_pdf_prepare(run_pdf_context_t* ctx) {
    if (!ctx) {
        return 1;
    }

    ctx->margin_unit    = lib_pdf_unitdef(ctx->margin);
    if (ctx->font) {
        ctx->font->unit = lib_pdf_unitdef(ctx->font->size);
    }

    return lib_doc_context_prepare((run_doc_context_t*) ctx);
}

static int lib_pdf_ctx_init(run_pdf_config_t* cnf, run_pdf_context_t* ctx) {
    if (!cnf || !ctx) {
        return 1;
    }

    // config -> context
    ctx->charset             = cnf->charset;
    ctx->encoding            = cnf->encoding;
    ctx->encoding_id         = cnf->encoding_id;
    ctx->title               = cnf->title;
    ctx->margin              = cnf->margin;
    ctx->font                = cnf->font;
    ctx->data                = NULL;
    ctx->size                = 0;

    ctx->use_unicode         = cnf->use_unicode;

    ctx->use_font_embedded   = cnf->use_font_embedded;
    ctx->font_file_name      = cnf->font_file_name;

    ctx->out_file_name       = cnf->out_file_name;
    ctx->out                 = cnf->out;

    ctx->font_widths_type    = cnf->font_widths_type;
    ctx->font_cmap_type      = cnf->font_cmap_type;
    ctx->font_widths         = NULL;

    ctx->use_font_resolver   = true; // Use font resolver
    ctx->use_font_force      = true; // Force font embedded
    ctx->use_font_file       = false;
    ctx->use_font_descriptor = false;
    ctx->font_data           = NULL;
    ctx->font_data_size      = 0;

    return lib_pdf_prepare(ctx);
}

static int lib_pdf_document(run_pdf_context_t* ctx) {
    // DOCUMENT
    // HEAD
    if (ctx->use_head) {
        lib_pdf_head(ctx);
    }

    lib_pdf_body(ctx);
    return 0;
}

static int lib_pdf_head(run_pdf_context_t* ctx) {
    fprintf(stderr, ">> lib_pdf_head\n");

    // if (ctx->use_charset) {
    // }
    // if (ctx->use_title) {
    // }

    return 0;
}

static int lib_pdf_margin(run_pdf_context_t* ctx) {
    // fprintf(ctx->out, "margin: %s%s;", ctx->margin, ctx->margin_unit);
    return 0;
}

static int lib_pdf_font(run_pdf_context_t* ctx) {

    // if (ctx->use_font_name) {
    //     fprintf(ctx->out, "font-family: %s;", ctx->font->name);
    // }
    // if (ctx->use_font_style) {
    //     fprintf(ctx->out, "font-style: %s;", ctx->font->style);
    // }
    // if (ctx->use_font_weight) {
    //     fprintf(ctx->out, "font-weight: %s;", ctx->font->weight);
    // }
    // if (ctx->use_font_size) {
    //     fprintf(ctx->out, "font-size: %s%s;", ctx->font->size, ctx->font->unit);
    // }
    
    return 0;
}

static int lib_to_pt(const char* value) {
    // TODO: px/mm/cm -> pt
    return atoi(value);
}

static int lib_to_line_offset(int font_size) {
    return font_size * 1.5;
}

static int _cmap_init(lib_pdf_cmap_t* cmap) {
    if (!cmap) {
        return 1;
    }
    cmap->size       = 0;     // CMap size
    cmap->capacity   = 0;     // CMap capacity
    cmap->idx        = 0;     // CMap index
    cmap->carr_idx   = 0;     // CMap array index
    cmap->gap        = -1;    // CMap gap index
    cmap->start      = 0;     // CMap start index
    cmap->use_predef = false; // Use predefined mode
    return 0;
}

static lib_pdf_cmap_t* _cmap_new(size_t capacity) {
   lib_pdf_cmap_t* cmap = (lib_pdf_cmap_t*) malloc(sizeof(lib_pdf_cmap_t));
   if (cmap == NULL) {
      return NULL;
   }
   _cmap_init(cmap);
   cmap->buf = (lib_pdf_char_t*) malloc(capacity * sizeof(lib_pdf_char_t));
   cmap->capacity = capacity;
   return cmap;
}

/**
 * Create predefined CMap [0..255]
 * By default use ASCII code page.
 * But we can use other code pages.
 * For example: CP1251.
 */
static int _cmap_predef(run_pdf_context_t* ctx, lib_pdf_cmap_t* cmap) {
    
    int size = 256;
    lib_pdf_char_t e;
    int cmap_idx  = 0;

    for (int i = 0; i < size; i++) {

        cmap_idx = i;

        e.idx   = cmap_idx;
        e.icode = cmap_idx;
        e.ucode = cmap_idx;
        e.width = _cmap_get_width(ctx, cmap, &e);

        bool block_a =  (cmap_idx >= 32 && cmap_idx <= 127);  // [032..127] ASCII
        bool block_b =  (cmap_idx >= 160 && cmap_idx <= 255); // [160..255] NLS

        e.is_predef = block_a || block_b;

        cmap->buf[i] = e;
    }
    return size;
}

/**
 * Find icode in CMap
 */
static lib_pdf_char_t* _cmap_find_icode(lib_pdf_cmap_t* cmap, int icode) {
    lib_pdf_char_t* p = cmap->buf;
    for (int i = 0; i < cmap->size; i++) {
        if (icode == p->icode) {
            return p;
        }
        p++;
    }
    return NULL;
}

/**
 * Find ucode in CMap
 */
static lib_pdf_char_t* _cmap_find_ucode(lib_pdf_cmap_t* cmap, int ucode) {
    lib_pdf_char_t* p = cmap->buf;
    for (int i = 0; i < cmap->size; i++) {
        if (ucode == p->ucode) {
            return p;
        }
        p++;
    }
    return NULL;
}

static bool _cmap_has_icode(lib_pdf_cmap_t* cmap, int icode) {
    return _cmap_find_icode(cmap, icode) != NULL;
}

static bool _cmap_has_ucode(lib_pdf_cmap_t* cmap, int ucode) {
    return _cmap_find_ucode(cmap, ucode) != NULL;
}

/**
 * Find and return CMap index of first not predefined element
 */
static int _cmap_find_gap(lib_pdf_cmap_t* cmap) {
    lib_pdf_char_t* p = cmap->buf;
    int start = cmap->gap + 1;
    p += start;
    for (int i = start; i < cmap->size; i++) {
        if (!(p->is_predef)) {
            return i;
        }
        p++;
    }
    return -1;
}

static int _cmap_def_width() {
    return 600;
}

static int _cmap_get_width(run_pdf_context_t* ctx, lib_pdf_cmap_t* cmap, lib_pdf_char_t* c) {

    #ifdef LIB_PDF_DEBUG_LL
    fprintf(stderr, "-> get_width\n");
    #endif

    int width = 0;

    if (c == NULL) {

        #ifdef LIB_PDF_DEBUG_LL
        fprintf(stderr, "<- get_width: char is NULL, return %d\n", width);
        #endif

        return width;
    }

    #ifdef LIB_PDF_DEBUG_LL
    fprintf(stderr, "   get_width: type=%d, icode=%d, ucode=%d\n", ctx->font_widths_type, c->icode, c->ucode);
    #endif

    const int* font_widths = ctx->font_widths;
    if (font_widths == NULL) {

        width = _cmap_def_width();
        #ifdef LIB_PDF_DEBUG_LL
        fprintf(stderr, "<- get_width: font_widths is NULL, return %d\n", width);
        #endif

        return width;
    }

    if (ctx->font_widths_type == LIB_PDF_FONT_WIDTHS_TYPE_INT) {

       // LIB_PDF_FONT_WIDTHS_TYPE_INT: by icode [0..255]
        for (int i = 0; i < 256; i++) {
            if (i == c->icode) {
                width = font_widths[i];
                #ifdef LIB_PDF_DEBUG_LL
                fprintf(stderr, "<- get_width: font_widths found, return %d\n", width);
                #endif
                return width;
            }
        }
    } else if (ctx->font_widths_type == LIB_PDF_FONT_WIDTHS_TYPE_EXT) {

        // LIB_PDF_FONT_WIDTHS_TYPE_EXT: by ucode [0..65535]
        for (int i = 0; i < 65536; i++) {
            if (i == c->ucode) {
                width = font_widths[i];
                #ifdef LIB_PDF_DEBUG_LL
                fprintf(stderr, "<- get_width: font_widths found, return %d\n", width);
                #endif
                return width;
            }
        }
    } else if (ctx->font_widths_type == LIB_PDF_FONT_WIDTHS_TYPE_FONT) {
        // TODO: Not implemnted yet
    }

    width = _cmap_def_width();
    #ifdef LIB_PDF_DEBUG_LL
    fprintf(stderr, "<- get_width: font_widths not found, return %d\n", width);
    #endif

    return width;
}

/**
 * Add a char to CMap: icode, ucode.
 * We use 2 Predefined modes:
 * - Predefined = true : find gap
 * - Predefined = false: add new index 
 */
static lib_pdf_char_t* _cmap_add_char(run_pdf_context_t* ctx, lib_pdf_cmap_t* cmap, uint8_t icode, uint32_t ucode) {

    #ifdef LIB_PDF_DEBUG_LL
    fprintf(stderr, ">> _cmap_add_char: icode=%d, ucode=%d\n", icode, ucode);
    #endif

    //if (ucode == NO_CHR) {
    //    // Not found char in UniMap
    //    fprintf(stderr, ">> Not found code in UniMap [NO_CHR]: %d\n", icode);
    //}

    bool success = false;
    if (cmap->use_predef) {
        cmap->idx = _cmap_find_gap(cmap);

        #ifdef LIB_PDF_DEBUG_LL
        fprintf(stderr, ">> _cmap_find_gap: cmap_size=%d, cmap_gap=%d, cmap_idx=%d\n", cmap->size, cmap->gap, cmap->idx);
        #endif

        if (cmap->idx < 0) {
            #ifdef LIB_PDF_ERROR
            fprintf(stderr, ">> _cmap_add_char: Not found gap in CMap: %d, %d\n", cmap->size, cmap->gap);
            #endif
        } else {
            #ifdef LIB_PDF_DEBUG_LL
            fprintf(stderr, ">> _cmap_add_char: Found gap\n");
            #endif
            success = true;
            cmap->gap = cmap->idx; 
            cmap->carr_idx = cmap->idx;
        }
        
    } else {
        
        if (cmap->size + 1 > cmap->capacity) {
            #ifdef LIB_PDF_DEBUG_LL
            fprintf(stderr, ">> _cmap_add_char: grow: size=%d, capacity=%d\n", cmap->size, cmap->capacity);
            #endif
            cmap->capacity = cmap->capacity * 2;

            // TODO: Check realloc result and throw error if it is NULL
            cmap->buf = (lib_pdf_char_t*) realloc(cmap->buf, cmap->capacity);
            if (cmap->buf == NULL) {
                return NULL;
            }

            #ifdef LIB_PDF_DEBUG_LL
            fprintf(stderr, ">> _cmap_add_char: realloc success\n");
            #endif
        }
        success = true;
        cmap->carr_idx = cmap->size;
        cmap->size++;
        cmap->idx++;
    }

    if (!success) {
        return NULL;
    }

    lib_pdf_char_t* p = &(cmap->buf[cmap->carr_idx]);
    p->icode = icode;
    p->ucode = ucode;
    p->width = _cmap_get_width(ctx, cmap, p);
    p->idx   = cmap->idx;
    p->is_predef = false;

    return p;
}

/**
 * Dump CMap in DEBUG mode
 */
static void _cmap_dump(lib_pdf_cmap_t* cmap) {
    lib_pdf_char_t* p = cmap->buf;
    for (int i = 0; i < cmap->size; i++) {
        fprintf(stderr, "idx: %d, icode: %d, ucode: %d, width: %d, [%s]\n", p->idx, p->icode, p->ucode, p->width, (p->is_predef ? "+" : " "));
        p++;
    }
}

static bool _is_br_sep(uint32_t ucode) {
    return ucode == ' ';
}

static bool _is_nonbr_sep(uint32_t ucode) {
    return ucode == ',' || ucode == ';';
}

static int _find_br_sep(uint32_t* buf, int len) {
    for (int k = len - 1; k--; k <= 0) {
        if (_is_br_sep(buf[k])) {
            return k;
        }
    }
    return -1;
}

static int _line_init(lib_pdf_line_t* line) {
    if (!line) {
        return 1;
    }
    line->width = 0;
    line->len   = 0;
    line->pos2  = -1;
    line->len2  = 0;
    line->flush = false;
    return 0;
}

static int _line_find_br_sep(lib_pdf_char_t* buf, int len) {
    for (int k = len - 1; k--; k <= 0) {
        if (_is_br_sep(buf[k].ucode)) {
            return k;
        }
    }
    return -1;
}


static int _print_idx(run_pdf_context_t* ctx, int idx, bool out_mode) {
    if (out_mode) {
        return fprintf(ctx->out, "%02X", idx);
    } else {
        return 2; // <xx>
    }
}

/**
 * Print char (non unicode symbol)
 */
static int _print_icode(run_pdf_context_t* ctx, int icode, bool out_mode) {
    if (out_mode) {
        if (icode == '(') {
            return fprintf(ctx->out, "\\(");
        } else if (icode == ')') {
            return fprintf(ctx->out, "\\)");
        } else {
            return fprintf(ctx->out, "%c", (char) icode);
        }
    } else {
        if (icode == '(') {
            return 2;
        } else if (icode == ')') {
            return 2;
        } else {
            return 1;
        }
    }
}

/**
 * Print char (non unicode symbol)
 */
static int _print_ucode(run_pdf_context_t* ctx, uint32_t ucode, bool out_mode) {
    if (out_mode) {
        if (ucode == '(') {
            return fprintf(ctx->out, "\\(");
        } else if (ucode == ')') {
            return fprintf(ctx->out, "\\)");
        } else {
            return fprintf(ctx->out, "%c", (char) ucode);
        }
    } else {
        if (ucode == '(') {
            return 2;
        } else if (ucode == ')') {
            return 2;
        } else {
            return 1;
        }
    }
}


static int _line_add(lib_pdf_line_t* line, lib_pdf_char_t* p, int font_size) {

    #ifdef LIB_PDF_DEBUG_LL
    fprintf(stderr, ">> line_add: start\n");
    #endif

    if (!line) {

        #ifdef LIB_PDF_DEBUG_LL
        fprintf(stderr, ">> line_add: line: Null pointer error\n");
        #endif

        return 1;
    }

    if (!p) {

        #ifdef LIB_PDF_DEBUG_LL
        fprintf(stderr, ">> line_add: char: Null pointer error\n");
        #endif

        return 1;
    }

    // Calculate real width of char for font size
    int width = p->width * font_size; // width in 1/1000 pt x font size

    line->buf[line->len].ucode = p->ucode;
    line->buf[line->len].idx   = p->idx;
    line->buf[line->len].width = width;
    line->len++;
    line->width += width;

    #ifdef LIB_PDF_DEBUG_LL
    fprintf(stderr, ">> line_add: end\n");
    #endif

    return 0;
}

/**
 * Flush line to output
 */
static int _line_flush(run_pdf_context_t* ctx, lib_pdf_line_t* line, bool out_mode) {

    #ifdef LIB_PDF_DEBUG_LL
    fprintf(stderr, ">> line_flush: start\n");
    #endif

    if (!line) {

        #ifdef LIB_PDF_DEBUG_LL
        fprintf(stderr, ">> line_flush: line: Null pointer error\n");
        #endif

        return 0;
    }
    int size = line->len;
    int len = 0;

    if (ctx->use_unicode) {
        // For unicode print special index
        for (int k = 0; k < size; k++) {
            int idx = line->buf[k].idx;
            len += _print_idx(ctx, idx, out_mode);
        }
    } else {
        // Print char (non unicode symbol)
        for (int k = 0; k < size; k++) {
            uint32_t ucode = line->buf[k].ucode;
            len += _print_ucode(ctx, ucode, out_mode);
        }
    }

    line->width = 0;
    line->len = 0;

    #ifdef LIB_PDF_DEBUG_LL
    fprintf(stderr, ">> line_flush: end\n");
    #endif

    return len;
}

// SHIFT
static int _line_shift(lib_pdf_line_t* line) {

    #ifdef LIB_PDF_DEBUG_LL
    fprintf(stderr, ">> line_shift: start\n");
    #endif

    if (!line) {

        #ifdef LIB_PDF_DEBUG_LL
        fprintf(stderr, ">> line_shift: line: Null pointer error\n");
        #endif

        return 1;
    }
    if (line->len2 <= 0 || line->pos2 < 0) {

        #ifdef LIB_PDF_DEBUG_LL
        fprintf(stderr, ">> line_shift: No shift\n");
        #endif

        return 0;
    }

    // reset line width because new chars after shift
    line->width = 0;

    int shift = line->pos2 == 0 ? 1 : line->pos2; 
    for (int k = 0; k < line->len2; k++) {
        line->buf[k] = line->buf[k + shift];
        line->width += line->buf[k].width; 
    }
    line->len  = line->len2;
    line->pos2 = -1;
    line->len2 = 0;

    #ifdef LIB_PDF_DEBUG_LL
    fprintf(stderr, ">> line_shift: end\n");
    #endif

    return 0;
}

static int _line_break(lib_pdf_line_t* line) {
    
    #ifdef LIB_PDF_DEBUG_LL
    fprintf(stderr, ">> line_break: start\n");
    #endif

    if (!line) {
        return 1;
    }

    //>>
    line->pos2 = _line_find_br_sep(line->buf, line->len);
    line->len2 = 0;
    if (line->pos2 >= 0) {
        int shift = line->pos2 == 0 ? 1 : line->pos2;
        line->len2 = line->len - shift;
        line->len = shift; 
    }

    //line_width = e.width;
    line->width = 0;
    //line->flush = true;

    #ifdef LIB_PDF_DEBUG_LL
    fprintf(stderr, ">> line_break: end\n");
    #endif

    return 0;
}

////////////////////////////////////////////////////////////////////////////

// OS PATH_MAX
// https://habr.com/ru/companies/pvs-studio/articles/684636/

#ifdef WIN32

// wstrlib

static char* _wcstombs_win(UINT cp, const wchar_t* wstr, int wlen) {
    if (!wstr) {
        return NULL;
    }
    int len = WideCharToMultiByte(cp, 0, wstr, wlen, NULL, 0, NULL, NULL);
    char* str = malloc(len + 1); //lib_strnew(len);
    str[0] = '\0';
    WideCharToMultiByte(cp, 0, wstr, -1, str, len, NULL, NULL);
    str[len] = '\0';
    return str;
}

static char* lib_wcstombs(const wchar_t* wstr) {
    if (!wstr) {
        return NULL;
    }
    return _wcstombs_win(CP_UTF8, wstr, wcslen(wstr)); 
}

// dirlib

static wchar_t* getCurDirW() {
    /* Current directory */
    WCHAR buf[MAX_PATH];
    if (GetCurrentDirectoryW(sizeof(buf) / sizeof(WCHAR), buf) == 0) {
        return NULL;
    }
    return _wcsdup(buf);
}

static char* lib_get_cwd() {
    wchar_t* wdir = getCurDirW();
    if (wdir == NULL) {
        return NULL;
    }
    char* dir = lib_wcstombs(wdir);
    free(wdir);
    if (dir == NULL) {
        return NULL;
    }
    //free(wdir);
    return dir;
}

#else

static char* lib_get_cwd() {
  /* Current directory */
  char buf[PATH_MAX];
  //errno = 0;
  if (getcwd(buf, sizeof(buf)) == NULL) {
      return NULL;
  }
  return strdup(buf);
}

#endif

////////////////////////////////////////////////////////////////////////////


/**
 * Return file name (*.width) by font name
 */
static char* _font_widths_file_name(const char* font_name) {

    //fprintf(stderr, ">> _font_widths_file_name\n");

    if (!font_name) {
        return NULL;
    }

    char* cwd = lib_get_cwd(); // [allocate]
    if (!cwd) {
        return NULL;
    }

    char* dir = "/res/fonts/";
    char* ext = ".width";

    int len = strlen(cwd);
    len += strlen(dir);
    len += strlen(font_name);
    len += strlen(ext);

    char* str = (char*) malloc(len + 1);
    strcpy(str, cwd);
    strcat(str, dir);
    strcat(str, font_name);
    strcat(str, ext);

    free(cwd);

    str[len] = '\0';

    #ifdef _WIN32
    for (int i = 0; i < len; i++) {
       if (str[i] == '/') {
            str[i] = '\\';
        }
    } 
    #endif

    //fprintf(stderr, ">> _font_widths_file_name: %s\n", str);

    return str;
}

static bool _is_space(char* str) {
    return (*str == ' ' || *str == '\t');
}

static bool _is_skip(char* str) {
    return (*str == '\0' || *str == '#');
}

static bool _is_shift(char* str) {
    return (!_is_space(str) && !_is_skip(str));
}

/**
 * Read line from font widths file
 */
static int _font_widths_read_line(int* width, int* count, char* line) {
    *width = 0;
    *count = 0;

    //fprintf(stderr, ">> read_line: %s\n", line);

    if (line == NULL) {
        return 1;
    }

    // skip
    if (_is_skip(line)) {
        //fprintf(stderr, ">> read_line: return-skip-1\n");
        return 0;
    }

    char* str = line;
    char* val = str;
    int len   = 0;
    char col[100];

    // trim left
    while (_is_space(str)) {
        str++;
    }

    // skip
    if (_is_skip(str)) {
        //fprintf(stderr, ">> read_line: return-skip-2\n");
        return 0;
    }

    val = str;

    // shift to separators or end string
    while (_is_shift(str)) {
        str++;
        len++;
    }

    strncpy(col, val, len);
    *width = atoi(col);
    *count = 1;

    // end
    if (_is_skip(str)) {
        //fprintf(stderr, ">> read_line: return-skip-3\n");
        return 0;
    }

    // trim left
    while (_is_space(str)) {
        str++;
    }

    // end
    if (_is_skip(str)) {
        //fprintf(stderr, ">> read_line: return-skip-4\n");
        return 0;
    }

    val = str;
    len = 0;

    // shift to separators or end string
    while (_is_shift(str)) {
        str++;
        len++;
    }

    strncpy(col, val, len);
    *count = atoi(col);

    return 0;
}

#ifdef _WIN32
#define GETLINE_MINSIZE 16
int _getline_win(char** line, size_t* n, FILE* file) {
    int ch;
    int i = 0;
    char free_on_err = 0;
    char *p;

    errno = 0;
    if (line == NULL || n == NULL || file == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (*line == NULL) {
        *n = GETLINE_MINSIZE;
        *line = (char*) malloc( sizeof(char) * (*n));
        if (*line == NULL) {
            errno = ENOMEM;
            return -1;
        }
        free_on_err = 1;
    }

    for (i = 0; ; i++) {
        ch = fgetc(file);
        while (i >= (*n) - 2) {
            *n *= 2;
            p = realloc(*line, sizeof(char) * (*n));
            if (p == NULL) {
                if (free_on_err)
                    free(*line);
                errno = ENOMEM;
                return -1;
            }
            *line = p;
        }
        if (ch == EOF) {
            if (i == 0) {
                if (free_on_err)
                     free(*line);
                return -1;
            }
            (*line)[i] = '\0';
            *n = i;
            return i;
        }

        if (ch == '\n') {
            (*line)[i] = '\n';
            (*line)[i+1] = '\0';
            *n = i+1;
            return i+1;
        }
        (*line)[i] = (char)ch;
    }
}
#else
ssize_t _getline_nix(char** line, size_t* cap, FILE* file) {
    return getline(line, cap, file);
}
#endif

ssize_t _getline(char** line, size_t* cap, FILE* file) {
    #ifdef _WIN32
    return _getline_win(line, cap, file);
    #else
    return _getline_nix(line, cap, file);
    #endif
}

/**
 * Initialize font widths EXTERNAL (File)
 */
static int _font_widths_init_ext(run_pdf_context_t* ctx, const char* font_name) {

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr,">> font_widths_init_ext: start\n");
    #endif

    if (!font_name) {
        #ifdef LIB_PDF_ERROR
        fprintf(stderr, "Font name is empty\n");
        #endif

        #ifdef LIB_PDF_DEBUG
        fprintf(stderr,">> font_widths_init_ext: ERROR\n");
        #endif

        return 1;
    }

    char* file_name = _font_widths_file_name(font_name);
    if (!file_name) {
        #ifdef LIB_PDF_ERROR
        fprintf(stderr,"Font file name is empty");
        #endif
        return 1;
    }

    FILE* file = fopen(file_name, "rb");
    if (!file) {
        #ifdef LIB_PDF_ERROR
        fprintf(stderr,"Font file not found: %s\n", file_name);
        #endif
        free(file_name);
        return 1;
    }

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr,"Found font file: %s\n", file_name);
    #endif

    int* font_widths = (int*) malloc(65536 * sizeof(int));
    if (font_widths == NULL) {
        free(file_name);

        #ifdef LIB_PDF_ERROR
        fprintf(stderr,"Out of memory: font_widths\n");
        #endif

        return 1;
    }

    int i = 0;
    int width = 0;
    int count = 0;

    char* line   = NULL;
    size_t cap   = 0;
    size_t len   = 0;

    while ( (len = _getline(&line, &cap, file)) != -1 ) {
        if (_font_widths_read_line(&width, &count, line) != 0) {
            
            #ifdef LIB_PDF_ERROR
            fprintf(stderr, "Read font line error\n");
            #endif

            fclose(file);
            free(file_name);
            free(font_widths);
            return 1;
        }

        if (count > 0) {
            for (int k = 0; k < count; k++) {
                font_widths[i + k] = width;
            }
            i += count;
        }
    }

    free(line);

    ctx->font_widths = font_widths;

    fclose(file);
    free(file_name);

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr,">> font_widths_init_ext: count=65536\n");
    fprintf(stderr,">> font_widths_init_ext: end\n");
    #endif

    return 0;
}

/**
 * Initialize font widths INTERNAL (Array)
 */
static int _font_widths_init_int(run_pdf_context_t* ctx, const char* font_name) {
    
    #ifdef LIB_PDF_DEBUG
    fprintf(stderr,">> font_widths_init_int: start\n");
    #endif

    ctx->font_widths = NULL;

    // Helvetica
    if (lib_stristr(font_name, "Helvetica") == font_name) {

        if (ctx->encoding_id == LIB_ENC_CP1251_ID) {
            ctx->font_widths = helvetica_cp1251;
        } else if (ctx->encoding_id == 0) {
            ctx->font_widths = helvetica;
        }

    // Times
    } else if (lib_stristr(font_name, "Times") == font_name) {

        if (ctx->encoding_id == LIB_ENC_CP1251_ID) {
            ctx->font_widths = times_cp1251;
        } else if (ctx->encoding_id == 0) {
            ctx->font_widths = times;
        }
    } 

    if (ctx->font_widths != NULL) {
        #ifdef LIB_PDF_DEBUG
        fprintf(stderr, "Found font: %s\n", font_name);
        fprintf(stderr,">> font_widths_init_int: end\n");
        #endif
        return 0;
    }

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr,">> font_widths_init_int: ERROR\n");
    #endif

    return 1;
}

static int _font_widths_init(run_pdf_context_t* ctx, const char* font_name) {
    if (ctx->font_widths_type == LIB_PDF_FONT_WIDTHS_TYPE_INT) {
        return _font_widths_init_int(ctx, font_name);
    }
    if (ctx->font_widths_type == LIB_PDF_FONT_WIDTHS_TYPE_EXT) {
        return _font_widths_init_ext(ctx, font_name);
    }
    if (ctx->font_widths_type == LIB_PDF_FONT_WIDTHS_TYPE_FONT) {
        // Not implemented yet
        //return _font_widths_init_font(ctx, font_name);
    }
    ctx->font_widths = NULL;
    return 1;

}

static int lib_pdf_font_widths_init(run_pdf_context_t* ctx, const char* font_name) {

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr, "\n");
    fprintf(stderr,">> pdf_font_widths_init: start\n");
    #endif

    ctx->font_widths = NULL;

    if (font_name == NULL) {
        return 1;
    }

    ctx->font_widths_type = LIB_PDF_FONT_WIDTHS_TYPE_DEF;

    int errval = _font_widths_init(ctx, font_name);
    if (errval != 0 && (
           ctx->font_widths_type == LIB_PDF_FONT_WIDTHS_TYPE_NONE 
        || ctx->font_widths_type == LIB_PDF_FONT_WIDTHS_TYPE_INT
        || ctx->font_widths_type == LIB_PDF_FONT_WIDTHS_TYPE_EXT)) {

        // none -> int
        // ext  -> int
        // int  -> ext

        if (ctx->font_widths_type == LIB_PDF_FONT_WIDTHS_TYPE_NONE) {
            ctx->font_widths_type = LIB_PDF_FONT_WIDTHS_TYPE_INT;
        } else if (ctx->font_widths_type == LIB_PDF_FONT_WIDTHS_TYPE_INT) {
            ctx->font_widths_type = LIB_PDF_FONT_WIDTHS_TYPE_EXT;
        } else if (ctx->font_widths_type == LIB_PDF_FONT_WIDTHS_TYPE_EXT) {
            ctx->font_widths_type = LIB_PDF_FONT_WIDTHS_TYPE_INT;
        }

        errval = _font_widths_init(ctx, font_name);
    }

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr,">> Font widths are %sinitialized\n", (ctx->font_widths == NULL ? "not " : ""));
    #endif

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr,">> pdf_font_widths_init: end\n");
    #endif

    return errval;
} 

static int lib_pdf_font_init(run_pdf_context_t* ctx, pdf_doc* pdf) {

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr, ">> Processing font file: start\n");
    #endif

    if (ctx->font_file_name == NULL) {

        #ifdef LIB_PDF_DEBUG
        fprintf(stderr, ">> Font file      : NULL\n");
        #endif

        if (ctx->use_font_embedded) {
            fprintf(stderr, "Error loading font file: NULL\n");
            if (ctx->use_font_resolver) {
                // Try generate PDF without font file
                ctx->use_font_embedded = false;
            } else {
                return 1;
            }
        }

    } else {

        #ifdef LIB_PDF_DEBUG
        fprintf(stderr, ">> Font file      : %s\n", ctx->font_file_name);
        #endif

        char* ttf_font_name = pdf_set_font_ttf(pdf, ctx->font_file_name);

        #ifdef LIB_PDF_DEBUG
        fprintf(stderr, ">> Read font TTF  : %s\n", ttf_font_name);
        #endif

        if (ttf_font_name != NULL) {
            ctx->use_font_file = true;
        }

        if (pdf->font_data == NULL) {
            fprintf(stderr, "Error loading font file: %s\n", ctx->font_file_name);
            if (ctx->use_font_resolver) {
                // Try generate PDF without font file
                ctx->use_font_embedded = false;
            } else {
                return 1;
            }
        } else {
            ctx->font_data = pdf->font_data;
            ctx->font_data_size = pdf->font_data_len;
        }

        if (ctx->use_font_force && pdf->font_data != NULL) {

            #ifdef LIB_PDF_DEBUG
            fprintf(stderr, ">> Force embedded\n");
            #endif

            ctx->use_font_embedded = true;
        }

        if (ctx->use_font_embedded) {

            /*
            #ifdef LIB_PDF_DEBUG
            fprintf(stderr, ">> Reading font file: start\n");
            #endif

            int errval = lib_io_read_all_bytes(font_file_name, &font_data, &font_data_size);
            if (errval != 0) {
                    
                fprintf(stderr, "Error loading font file: %s\n", font_file_name);
                if (use_font_resolver) {
                    // Try generate PDF without font file
                    #ifdef LIB_PDF_DEBUG
                    fprintf(stderr, ">> Try use resolver\n");
                    #endif

                    use_font_embedded = false;
                } else {
                    return 1;
                }
            } else {
                #ifdef LIB_PDF_DEBUG
                fprintf(stderr, ">> Reading font file: end\n");
                #endif
            }
            */

        }
    }

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr, ">> Processing font file: end\n");
    #endif

    return 0;
}

static int lib_pdf_unimap_init(run_pdf_context_t* ctx, lib_unimap_t* unimap) {
    #ifdef LIB_PDF_DEBUG
    fprintf(stderr, ">> Processing unicode: start\n");
    #endif

    if (ctx->encoding_id <= 0) {
        fprintf(stderr, "Encoding %s is not supported\n", ctx->encoding);
        return 1;
    }
    lib_unimap_get_unimap_by_id(unimap, ctx->encoding_id);

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr, ">> unimap.id      : %d\n", unimap->id);
    fprintf(stderr, ">> unimap.start   : %d\n", unimap->start);
    fprintf(stderr, ">> unimap.len     : %d\n", unimap->len);
    #endif

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr, ">> Processing unicode: end\n");
    #endif

    return 0;
}

static int lib_pdf_margin_init(run_pdf_context_t* ctx, const char* margin) {

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr, ">> Processing margin: start\n");
    #endif

    if (!margin) {
        return 1;
    }

    int val = lib_to_pt(margin);
    ctx->margin_left    = val;
    ctx->margin_right   = val;
    ctx->margin_top     = val;
    ctx->margin_bottom  = val;

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr, "\n");
    fprintf(stderr, ">> margin-left: %d, margin-right: %d, margin-top: %d, margin-bottom: %d\n", 
        ctx->margin_left, 
        ctx->margin_right,
        ctx->margin_top,
        ctx->margin_bottom);
    #endif

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr, ">> Processing margin: end\n");
    #endif

    return 0;
}

static int lib_pdf_page_init(run_pdf_context_t* ctx, const char* format) {

    // A4       : 595 x 842 pt, 210.0 x 297.0 mm
    // US Latter: 612 x 792 pt, 215.9 x 279.4 mm
    ctx->page_width     = 612;
    ctx->page_height    = 792;

    ctx->content_width  = ctx->page_width - ctx->margin_left - ctx->margin_right;
    ctx->content_height = ctx->page_height - ctx->margin_top - ctx->margin_bottom;
    ctx->line_page      = ctx->content_height / ctx->line_offset + 1;
    ctx->body_width     = ctx->content_width * 1000; // width in 1/1000 pt

    return 0;

}

static int lib_pdf_style_init(run_pdf_context_t* ctx) {
    #ifdef LIB_PDF_DEBUG
    fprintf(stderr, ">> Processing style: start\n");
    #endif

    if (ctx->use_margin) {
        lib_pdf_margin_init(ctx, ctx->margin);
    }
    if (ctx->use_font) {
        lib_font_info_t font     = lib_get_font_info(ctx->font);

        #ifdef LIB_PDF_DEBUG
        fprintf(stderr, "\n");
        fprintf(stderr, ">> font->name     : %s\n", font.name);
        fprintf(stderr, ">> font->bold     : %s\n", font.bold   ? "true" : "false");
        fprintf(stderr, ">> font->italic   : %s\n", font.italic ? "true" : "false");
        #endif

        if (font.name) {
            ctx->font_name = font.name;
        }

        if (ctx->font->size > 0) {
            ctx->font_size = lib_to_pt(ctx->font->size);
            ctx->line_offset = lib_to_line_offset(ctx->font_size);
       }
    }

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr, ">> Processing style: end\n");
    #endif

    return 0;
}

int lib_pdf_write_font(run_pdf_context_t* ctx, int ref) {
    int len = 0;
    
    len += fprintf(ctx->out, 
        "%d 0 obj"
        " <<"
        " /Type /Font"
        " /BaseFont /%s"
        " /Subtype /%s"
        " /Encoding /%s",
        ref,
        ctx->font_name,
        ctx->font_subtype,
        ctx->pdf_encoding);

    return len;
}

bool lib_pdf_is_valid_font_cmap_type(int font_cmap_type) {
    return (   font_cmap_type == LIB_PDF_FONT_CMAP_TYPE_NONE 
        || font_cmap_type == LIB_PDF_FONT_CMAP_TYPE_INT
        || font_cmap_type == LIB_PDF_FONT_CMAP_TYPE_PREDEF
        || font_cmap_type == LIB_PDF_FONT_CMAP_TYPE_EXT
        || font_cmap_type == LIB_PDF_FONT_CMAP_TYPE_FONT
    );
}

static int lib_pdf_font_cmap_type_init(run_pdf_context_t* ctx) {
    //int cmap_type = LIB_PDF_FONT_CMAP_TYPE_DEF;
    if (!lib_pdf_is_valid_font_cmap_type(ctx->font_cmap_type)) {
        ctx->font_cmap_type = LIB_PDF_FONT_CMAP_TYPE_DEF;
    }

    if (ctx->font_cmap_type == LIB_PDF_FONT_CMAP_TYPE_NONE) {

        // Need "glyph_id" or "widths" for "break line"
        bool need_cmap = ctx->use_unicode || ctx->use_break_line;
        if (need_cmap) {
            //if (ctx->font_file_name != NULL) {
            //    ctx->font_cmap_type = LIB_PDF_FONT_CMAP_TYPE_FONT;
            //}
            ctx->font_cmap_type = LIB_PDF_FONT_CMAP_TYPE_PREDEF;
        }
    }

    ctx->use_font_cmap            = ctx->font_cmap_type > 0;
    ctx->use_font_cmap_predef     = ctx->font_cmap_type == LIB_PDF_FONT_CMAP_TYPE_PREDEF;

    return 0;
}

int lib_pdf_body(run_pdf_context_t* ctx) {

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr, ">> pdf_body: start\n");
    #endif

    /////////////////////////////////////////////////////////////////////////////////////////////////
    // INIT: BEGIN
    /////////////////////////////////////////////////////////////////////////////////////////////////

    bool debug = false;
    ctx->pdf_version    = "1.5";
    ctx->pdf_encoding   = "WinAnsiEncoding";
    ctx->font_name      = "Helvetica";
    ctx->font_subtype   = "Type1"; // "TrueType";
    ctx->font_size      = lib_to_pt(LIB_PDF_FONT_SIZE);
    ctx->line_offset    = lib_to_line_offset(ctx->font_size);
    ctx->use_break_line = true;

    lib_pdf_margin_init(ctx, LIB_PDF_MARGIN); // by default: 72 pt = 1 inch
    lib_pdf_page_init(ctx, "A4");             // by default: A4

    int len            = 0;
    int offset         = 0;
    int xref_size      = 0;
    int xref_offset    = 0;
    int ref            = 0;
    int next_ref       = 0;
    int page           = 0;
    int line           = 0;
    int page_count     = 0;

    int errval         = 0;

    pdf_doc pdf;
    pdf.errval          = 0;
    pdf.width           = 0;
    pdf.height          = 0;
    pdf.font            = NULL;
    pdf.cid_font        = NULL;
    pdf.font_descriptor = NULL;
    pdf.font_data       = NULL;
    pdf.font_data_len   = 0;

    // FONT INIT
    errval = lib_pdf_font_init(ctx, &pdf);
    if (errval != 0) {
        // free ctx
        return errval;
    }

    // FONT CMAP TYPE INIT
    errval = lib_pdf_font_cmap_type_init(ctx);
    if (errval != 0) {
        // free ctx
        return errval;
    }

    // FONT WIDTH INIT
    errval = lib_pdf_font_widths_init(ctx, ctx->font->name);
    if (errval != 0) {
        // free ctx
        return errval;
    }

    // FONT + UNICODE INIT
    if (ctx->use_unicode) {
        ctx->use_font_descriptor = true;
    }
    if (ctx->use_font_embedded) {
        ctx->use_font_descriptor = true;
        ctx->use_unicode = true; // WHY?
    }
    if (ctx->use_unicode) {
        ctx->pdf_encoding = "Identity-H";
    }

    // UNIMAP INIT
    lib_unimap_t unimap;
    if (ctx->use_unicode) {
        errval = lib_pdf_unimap_init(ctx, &unimap);
        if (errval != 0) {
            // free ctx
            return errval;
        }
    }

    // STYLE INIT
    if (ctx->use_style) {
        errval = lib_pdf_style_init(ctx);
        if (errval != 0) {
            // free ctx
            return errval;
        }
    }

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr, "\n");
    fprintf(stderr, ">> use_break_line       : %s\n", (ctx->use_break_line ? "true" : "false"));
    fprintf(stderr, ">> content_width        : %d\n", ctx->content_width);
    fprintf(stderr, ">> body_width           : %d\n", ctx->body_width);
    fprintf(stderr, ">> use_font_cmap        : %s\n", (ctx->use_font_cmap ? "true" : "false"));
    fprintf(stderr, ">> use_font_cmap_predef : %s\n", (ctx->use_font_cmap_predef ? "true" : "false"));
    #endif

    /////////////////////////////////////////////////////////////////////////////////////////////////
    // INIT: END
    /////////////////////////////////////////////////////////////////////////////////////////////////


    char* BUF_BT = "BT\n";                                   // BEGIN
    char  BUF_HD[128];                                       // HEADER
    char* BUF_LF = ctx->use_unicode ? "<> Tj\n" : "() Tj\n"; // LINE FIRST
    char  BUF_LN[128];                                       // LINE NEXT
    char* BUF_ET = "ET\n";                                   // END

    int BUF_LEN    = 0; // template len
    int BUF_LN_LEN = 0; // tempate line next len

    BUF_LEN += strlen(BUF_BT);
    BUF_LEN += sprintf(BUF_HD, "/F1 %d Tf %d %d Td\n", ctx->font_size, ctx->margin_left, ctx->page_height - ctx->margin_top);
    BUF_LEN += strlen(BUF_LF);
    BUF_LEN += strlen(BUF_ET);

    BUF_LN_LEN = sprintf(BUF_LN, ctx->use_unicode ? "0 -%d Td\n<> Tj\n" : "0 -%d Td\n() Tj\n", ctx->line_offset);

    int MAX_PAGE = 8192;
    int MAX_XREF = 8192;

    int pages[MAX_PAGE];
    int xrefs[MAX_XREF];

    // Define
    int page_len;
    bool break_line;        // Break line flag      : '\n', '\n\r'
    bool break_line_force;  // Break line forse flag: when (line_width > body_width)
    bool new_line;          // Start new line flag
    bool new_page;          // Start new page flag

    // Init
    page_len   = 0;
    page       = 1;
    line       = 1;

    break_line = false;
    new_line   = true;
    new_page   = true;
    len        = 0;

    //int max_page = 1;
    page_len = BUF_LEN; // template len

    lib_pdf_cmap_t* cmap = NULL;
    int cmap_digits     = 2; // CMap output digits in index: <XX> or <XXXX>
    bool cmap_found     = false; // CMap found flag

    size_t i            = 0;
    int icode           = 0; // inp code
    int ucode           = 0; // uni code (code point)
    int next            = 0; // next uni code (code point)
    int seq             = 0; // sequence of char
    char* data          = ctx->data;

    //ctx->use_break_line      = true;
    //lib_pdf_font_cmap_type_init(ctx);

    if (ctx->use_font_cmap) {

        #ifdef LIB_PDF_DEBUG
        fprintf(stderr, ">> Processing CMap: start\n");
        #endif

        cmap = _cmap_new(256);
        cmap->use_predef = ctx->use_font_cmap_predef;
        
        if (ctx->use_font_cmap_predef) {

            #ifdef LIB_PDF_DEBUG
            fprintf(stderr, ">> Processing CMap: predef = yes\n");
            #endif

            // Initialize predefined map (ASCII)
            if (debug) {
                fprintf(stderr, ">> Initialize predefined map (ASCII)...\n");
            }
            
            cmap->start  = 0;
            cmap->size   = _cmap_predef(ctx, cmap);


        } else {

            #ifdef LIB_PDF_DEBUG
            fprintf(stderr, ">> Processing CMap: predef = no\n");
            #endif

            lib_pdf_char_t e;
            cmap->start  = 1;
            cmap->size   = 1;
            e.icode     = 0;
            e.ucode     = 0;
            e.width     = 0;
            e.idx       = 0;
            e.is_predef = false;
            cmap->buf[0] = e;

        }

        #ifdef LIB_PDF_DEBUG
        fprintf(stderr, ">> Processing CMap: end\n");
        #endif
    }

    if (debug) {
        fprintf(stderr, "CMap dump-1\n");
        _cmap_dump(cmap);
    }

    lib_pdf_line_t line_buf_v;
    lib_pdf_char_t char_buf[100];
    line_buf_v.buf = char_buf;

    lib_pdf_line_t* line_buf = &line_buf_v;

    _line_init(line_buf);

    lib_pdf_char_t* p = NULL;
    bool success = false;
                
    // Preprocessing

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr, "\n");
    fprintf(stderr, ">> Preprocessing data: start\n");
    #endif

    int break_line_count = 0;

    while (i < ctx->size) {

        icode = _u8(*data); // TODO: For one byte only 
        if (ctx->use_unicode) {
            seq = lib_enc_to_code(&unimap, ctx->encoding_id, data, &ucode);
        } else {
            seq = 1;
            ucode = icode;
        }

        break_line = false;
        break_line_force = false;

        switch (ucode) {
        case '\n':
            break_line = true;
            break;
        case '\r':
            if (i + 1 < ctx->size) {
                // TODO: One byte only?
                next = _u8(*(data + 1)); // get next code
                if (next == '\n') {
                    data++;
                    i++;
                }
            }
            break_line = true;
            break;
        default:

            success = false;
            p = NULL;

            if (ctx->use_font_cmap) {
                cmap_found = false;
                p = _cmap_find_ucode(cmap, ucode);
                cmap_found = p != NULL;
                success = cmap_found;

                #ifdef LIB_PDF_DEBUG_LL
                fprintf(stderr, ">> PRE: _cmap_find_ucode: ucode=%d [%s]\n", ucode, (cmap_found ? "+" : " "));
                #endif

                if (!cmap_found) {
                    if (ucode == NO_CHR) {
                        // Not found char in UniMap
                        fprintf(stderr, ">> Not found code in UniMap [NO_CHR]: %d\n", icode);
                    } else {
                        p = _cmap_add_char(ctx, cmap, icode, ucode);
                        success = p != NULL;
                    }
                }
            } else {
                success = true;

                lib_pdf_char_t z;
                p = &z;
                p->icode = icode;
                p->ucode = ucode;
                p->width = _cmap_get_width(ctx, NULL, p);
                p->idx   = 0;
                p->is_predef = false;

            }

            if (!success) {
                break;
            }

            //>>
            if (ctx->use_break_line) {
                break_line_count++;

                #ifdef LIB_PDF_DEBUG_LL
                fprintf(stderr, ">> Processing break line (%d): start\n", break_line_count);
                #endif

                _line_add(line_buf, p, ctx->font_size);
                line_buf->flush = false;

                // Break Line Algo
                if (line_buf->width >= ctx->body_width) {
                    //>>
                    _line_break(line_buf);
                    line_buf->flush = true;
                    break_line = true;
                    break_line_force = true;
                }

                if (line_buf->flush) {
                    // FLUSH
                    len += _line_flush(ctx, line_buf, false);
                    line_buf->flush = false;

                    // SHIFT
                    _line_shift(line_buf);
                }

                #ifdef LIB_PDF_DEBUG_LL
                fprintf(stderr, ">> Processing break line (%d): end\n", break_line_count);
                #endif

            } else {
                len += (ctx->use_unicode ?  _print_idx(ctx, p->idx, false) : _print_ucode(ctx, ucode, false));
            }
            //>>

            break;
        }

        new_line = break_line;
        new_page = false;
        if (break_line) {

            if (ctx->use_break_line && !break_line_force) {
                // FORCE FLUSH
                len += _line_flush(ctx, line_buf, false);
                line_buf->flush = false;

                // SHIFT
                _line_shift(line_buf);
            }

            len += BUF_LN_LEN;
            if (line > ctx->line_page) {

                //if (page + 1 > max_page) {
                //    break;
                //}

                // CLOSE CUR PAGE
                page_len += len;
                pages[page - 1] = page_len;

                // OPEN NEW PAGE
                new_page = true;
                page++;
                line = 1;
                len  = 0;
                page_len = BUF_LEN; // template len
            } else {
                line++;
            }

        }

        data += seq;
        i += seq;
    }

    //>>
    if (ctx->use_break_line) {

        #ifdef LIB_PDF_DEBUG
        fprintf(stderr, "\n");
        fprintf(stderr, ">> Preprocessing data: try last flush\n");
        #endif

        // FORCE FLUSH
        len += _line_flush(ctx, line_buf, false);
        line_buf->flush = false;

        // SHIFT
        _line_shift(line_buf);
    }
    //>>

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr, ">> Preprocessing data: end\n");
    #endif

    if (debug) {
        fprintf(stderr, "\n");
        fprintf(stderr, "CMap dump-2\n");
        _cmap_dump(cmap);
    }

    //fprintf(stderr, ">> page_count: %d\n", page);

    // last page
    page_len += len;
    pages[page - 1] += page_len;

    // Output

    int root_ref     = 0;
    int catalog_ref  = 0;
    int pages_ref    = 0;
    int page_ref     = 0; // foreach
    int contents_ref = 0; // foreach 
    int font_ref     = 0;

    // HEADER
    len = fprintf(ctx->out, "%%PDF-%s\n", ctx->pdf_version); // '%PDF-': first '%' for fprint only (!)
    offset  += len;
    xrefs[ref] = offset;

    // Type: Catalog
    ref++; // 1-Catalog/Root
    
    root_ref    = ref;
    catalog_ref = ref;
    
    len = fprintf(ctx->out, "%d 0 obj << /Type /Catalog /Pages %d 0 R >> endobj\n", ref, ref + 1);
    offset  += len;
    xrefs[ref] = offset;

    page_count = page;

    
    // Type: Pages
    ref++; // 2-Pages
    pages_ref = ref;
    len = fprintf(ctx->out, "%d 0 obj << /Type /Pages /Count %d /Kids [", ref, page_count);
    offset  += len;

    // Pages: foreach
    page_ref  = ref;
    for (size_t i = 0; i < page_count; i++) {
        page_ref++;
        if (page_count > 1) {
           len = fprintf(ctx->out, "\n ");
           offset += len;
        }
        len = fprintf(ctx->out, "%d 0 R", page_ref);
        offset += len;
    }

    if (page_count > 1) {
        len = fprintf(ctx->out, "\n");
        offset += len;
    }
    len = fprintf(ctx->out, "] >> endobj\n");

    offset  += len;
    xrefs[ref] = offset;

    font_ref = pages_ref + (page * 2) + 1;

    // Pages
    contents_ref = page_ref;

    // Pages: foreach
    for (size_t i = 0; i < page_count; i++) {
        // Type: Page
        ref++; // 3-Page<N>
        contents_ref++;
        len = fprintf(ctx->out, "%d 0 obj << /Type /Page /Contents %d 0 R /MediaBox [0 0 %d %d] /Parent %d 0 R /Resources << /Font << /F1 %d 0 R >> >> >> endobj\n", ref, contents_ref, ctx->page_width, ctx->page_height, pages_ref, font_ref);
        offset += len;
        xrefs[ref] = offset;
    }

    // Contents
    page       = 1;
    line       = 1;
    
    break_line = false;
    new_line   = true;
    new_page   = true;
    len        = 0;

    // >>> Stream: start
    ref++; // 4-Stream<N>
    len += fprintf(ctx->out, "%d 0 obj << /Length %d >> stream\n", ref, pages[page - 1]);
    len += fprintf(ctx->out, "%s", BUF_BT);
    len += fprintf(ctx->out, "%s", BUF_HD);
    len += fprintf(ctx->out, ctx->use_unicode ? "<" : "(");
    offset  += len;
    // >>>

    i          = 0;
    icode      = 0; // inp code
    ucode      = 0; // uni code (code point)
    seq        = 0; // sequence of char
    data       = ctx->data;

    // Output

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr, "\n");
    fprintf(stderr, ">> Writing data: start\n");
    #endif

    while (i < ctx->size) {

        icode = _u8(*data);
        if (ctx->use_unicode) {
            seq = lib_enc_to_code(&unimap, ctx->encoding_id, data, &ucode);
        } else {
            seq = 1;
            ucode = icode;
        }

        break_line = false;
        break_line_force = false;

        switch (ucode) {
        case '\n':
            //fprintf(stderr, "[N]: %d\n", i);
            break_line = true;
            break;
        case '\r':
            if (i + 1 < ctx->size) {
                // TODO: One byte only?
                next = _u8(*(data + 1)); // get next code
                if (next == '\n') {
                    data++;
                    i++;
                }
            }
            break_line = true;
            break;
        default:

            success = false;
            p = NULL;

            if (ctx->use_font_cmap) {
                cmap_found = false;
                p = _cmap_find_ucode(cmap, ucode);
                cmap_found = p != NULL;
                success = cmap_found;

                #ifdef LIB_PDF_DEBUG_LL
                fprintf(stderr, ">> OUT: _cmap_find_ucode: ucode=%d [%s]\n", ucode, (cmap_found ? "+" : " "));
                #endif

                if (!cmap_found) {
                    #ifdef LIB_PDF_ERROR
                    fprintf(stderr, "Char not found in CMap: icode=%d, ucode=%d\n", icode, ucode);
                    #endif
                }

            } else {
                success = true;

                lib_pdf_char_t z;
                p = &z;
                p->icode = icode;
                p->ucode = ucode;
                p->width = _cmap_get_width(ctx, NULL, p);
                p->idx   = 0;
                p->is_predef = false;

            }

            if (!success) {
                break;
            }

            //>>
            if (ctx->use_break_line) {

                _line_add(line_buf, p, ctx->font_size);
                line_buf->flush = false;

                // Break Line Algo
                if (line_buf->width  >= ctx->body_width) {
                    //>>
                    _line_break(line_buf);
                    line_buf->flush = true;
                    break_line = true;
                    break_line_force = true;

                }

                if (line_buf->flush) {
                    // FLUSH
                    len += _line_flush(ctx, line_buf, true);
                    line_buf->flush = false;

                    // SHIFT
                    _line_shift(line_buf);
                }

            } else {
                len += (ctx->use_unicode ? _print_idx(ctx, p->idx, true) : _print_ucode(ctx, ucode, true));
            }
            //>>

            break;
        }

        new_line = break_line;
        new_page = false;
        if (break_line) {
            
            if (ctx->use_break_line && !break_line_force) {
                // FORCE FLUSH
                len += _line_flush(ctx, line_buf, true);
                line_buf->flush = false;

                // SHIFT
                _line_shift(line_buf);
            }

            //fprintf(stderr, "[BR]: %d\n", i);
            if (line > ctx->line_page) {
                //if (page + 1 > max_page) {
                //    break;
                //}

                // CLOSE CUR PAGE

                // >>> Stream: end
                len += fprintf(ctx->out, ctx->use_unicode ? "> Tj\n" : ") Tj\n");
                len += fprintf(ctx->out, "%s", BUF_ET);
                len += fprintf(ctx->out, "endstream endobj\n");
                offset  += len;
                xrefs[ref] = offset;
                // >>>

                // OPEN NEW PAGE
                new_page = true;
                page++;
                line = 1;
                len  = 0;

                // >>> Stream: start
                ref++; // 4-Stream<N>
                len += fprintf(ctx->out, "%d 0 obj << /Length %d >> stream\n", ref, pages[page - 1]);
                len += fprintf(ctx->out, "%s", BUF_BT);
                len += fprintf(ctx->out, "%s", BUF_HD);
                len += fprintf(ctx->out, ctx->use_unicode ? "<" : "(");
                offset  += len;
                // >>>

            } else {
                line++;
            }
            
            len += fprintf(ctx->out, ctx->use_unicode ? "> Tj\n" : ") Tj\n");                             // BUF_LN_END
            len += fprintf(ctx->out, ctx->use_unicode ? "0 -%d Td\n<" : "0 -%d Td\n(", ctx->line_offset); // BUF_LN_BEGIN

            //len += fprintf(ctx->out, "0 -18 Td\n(");
            //len += fprintf(ctx->out, "(");

        }

        data += seq;
        i += seq;

    }

    //>>
    if (ctx->use_break_line) {

        #ifdef LIB_PDF_DEBUG
        fprintf(stderr, "\n");
        fprintf(stderr, ">> Writing data: try last flush\n");
        #endif

        // FORCE FLUSH
        len += _line_flush(ctx, line_buf, true);
        line_buf->flush = false;

        // SHIFT
        _line_shift(line_buf);
    }
    //>>


    // >>> Stream: end
    len += fprintf(ctx->out, ctx->use_unicode ? "> Tj\n" : ") Tj\n");
    len += fprintf(ctx->out, "%s", BUF_ET);
    len += fprintf(ctx->out, "endstream endobj\n");
    offset  += len;
    xrefs[ref] = offset;
    // >>>

    #ifdef LIB_PDF_DEBUG
    fprintf(stderr, ">> Writing data: end\n");
    #endif

    /*
      q 0 0 0 rg
      BT
      56 724 Td /F1 12 Tf[<01020304>]TJ
      ET
    */

    /*
      /Type
      /Font
      ...
      /FirstChar 0
      /LastChar 61
      /ToUnicode 20 0 R
      /Widths [
        0
        610
        443
        277
        333
        389
        250
        277
        500
        ...
      ]
      ...
      /FontDescriptor 19 0 R

    */

    /*
      20 0 obj
      <<
        /Length 21 0 R
      >>
      stream
      /CIDInit/ProcSet findresource begin
      12 dict begin
      begincmap
      /CIDSystemInfo<<
      /Registry (Adobe)
      /Ordering (UCS)
      /Supplement 0
      >> def
      /CMapName/Adobe-Identity-UCS def
      /CMapType 2 def
      1 begincodespacerange
      <00> <FF>
      endcodespacerange
      61 beginbfchar
      <01> <004C>
      <02> <0065>
      <03> <0074>
      <04> <2019>
      <05> <0073>
      <06> <0020>
      <07> <006A>
      <08> <0075>
      ...
      endbfchar
      endcmap
      CMapName currentdict /CMap defineresource pop
      end
      end
      endstream
      endobj
    */

    // Type: Font
    ref++; // 5-Font
    len = 0;


    len = lib_pdf_write_font(ctx, ref);

    next_ref = ref;
    if (ctx->use_font_descriptor) {
        next_ref++; // move to FontDescriptor
        len += fprintf(ctx->out, " /FontDescriptor %d 0 R", next_ref);
    }

    // ToUnicode
    if (ctx->use_unicode && ctx->use_font_cmap) {

        next_ref++; // move to ToUnicode
        len += fprintf(ctx->out, " /FirstChar 0");
        len += fprintf(ctx->out, " /LastChar %d", (cmap->size - 1));
        len += fprintf(ctx->out, " /ToUnicode %d 0 R", (next_ref));

        //>>>
        len += fprintf(ctx->out, " /Widths [");
        lib_pdf_char_t e;
        for (int i = 0; i < cmap->size; i++) {
            e = cmap->buf[i];
            len += fprintf(ctx->out, " %d", e.width);
        }
        len += fprintf(ctx->out, "]");
        //>>>

        //}

    } else {
        //len += fprintf(ctx->out, " /Subtype /%s", font_subtype);
        //len += fprintf(ctx->out, " /Encoding /%s", ctx->pdf_encoding);
    }

    len += fprintf(ctx->out, " >> endobj\n");



    offset  += len;
    xrefs[ref] = offset;

    // Type: FontDescriptor
    if (ctx->use_font_descriptor) {
        ref++; // 6-FontDescriptor
        len = 0;
        len += fprintf(ctx->out, "%d 0 obj\n", ref);
        len += fprintf(ctx->out, "<<\n");
        len += fprintf(ctx->out, "/Type /FontDescriptor\n");
        len += fprintf(ctx->out, "/Ascent 891\n");
        len += fprintf(ctx->out, "/CapHeight 981\n");
        len += fprintf(ctx->out, "/Descent -216\n");
        len += fprintf(ctx->out, "/Flags 4\n");
        len += fprintf(ctx->out, "/FontBBox [\n");
        len += fprintf(ctx->out, "  -543\n");
        len += fprintf(ctx->out, "  -303\n");
        len += fprintf(ctx->out, "  1278\n");
        len += fprintf(ctx->out, "  982\n");
        len += fprintf(ctx->out, "]\n");

        if (ctx->use_font_embedded) {
            len += fprintf(ctx->out, "/FontFile2 %d 0 R\n", (ref + 1));
        }

        len += fprintf(ctx->out, "/FontName /%s\n", ctx->font_name);
        len += fprintf(ctx->out, "/ItalicAngle 0\n");
        len += fprintf(ctx->out, "/StemV 80\n");
        len += fprintf(ctx->out, ">> endobj\n");

        offset  += len;
        xrefs[ref] = offset;

    }

    // Type: CMap
    if (ctx->use_unicode && ctx->use_font_cmap) {
        ref++; // 6|7-CMap
        len = 0;
        int cmap_len = 0;
        next_ref = ref;
        next_ref++;


        len += fprintf(ctx->out, "%d 0 obj << /Length %d 0 R >> stream\n", ref, next_ref);

        // Set offset and reset current len before output stream data
        offset  += len;
        len = 0;

        len += fprintf(ctx->out, "/CIDInit/ProcSet findresource begin\n");
        len += fprintf(ctx->out, "12 dict begin\n");
        len += fprintf(ctx->out, "begincmap\n");
        len += fprintf(ctx->out, "/CIDSystemInfo<<\n");
        len += fprintf(ctx->out, "/Registry (Adobe)\n");
        len += fprintf(ctx->out, "/Ordering (UCS)\n");
        len += fprintf(ctx->out, "/Supplement 0\n");
        len += fprintf(ctx->out, ">> def\n");
        len += fprintf(ctx->out, "/CMapName /Adobe-Identity-UCS def\n");
        len += fprintf(ctx->out, "/CMapType 2 def\n");
        len += fprintf(ctx->out, "1 begincodespacerange\n");
        len += fprintf(ctx->out, "<00> <FF>\n");
        len += fprintf(ctx->out, "endcodespacerange\n");

        //>>>
        len += fprintf(ctx->out, "%d beginbfchar\n", cmap->size);

        lib_pdf_char_t e;
        for (int i = cmap->start; i < cmap->size; i++) {
            e = cmap->buf[i];
            len += fprintf(ctx->out, "<%02X> <%04X>\n", e.idx, e.ucode);
        }
        //>>>

        len += fprintf(ctx->out, "endbfchar\n");
        len += fprintf(ctx->out, "endcmap\n");
        len += fprintf(ctx->out, "CMapName currentdict /CMap defineresource pop\n");
        len += fprintf(ctx->out, "end\n");
        len += fprintf(ctx->out, "end\n");

        // Set CMap len
        cmap_len = len;

        len += fprintf(ctx->out, "endstream\n");
        len += fprintf(ctx->out, "endobj\n");


        offset  += len;
        xrefs[ref] = offset;

        ref++; // 7|8-CMap: Length
        len = 0;
        len += fprintf(ctx->out, "%d 0 obj %d endobj\n", ref, cmap_len);
        offset  += len;
        xrefs[ref] = offset;
    }

    if (ctx->use_font_embedded) {
        ref++; // 9-FileData
        len = 0;

        //const char* font_file_name = ctx->font_file_name; // ..\\plazma-font\\fonts\\arial.ttf";
        //const char* font_file_name = "..\\plazma-font\\fonts\\Times New Roman.ttf";

        //char* font_data;
        //size_t font_data_size;
        //lib_io_read_all_bytes(font_file_name, &font_data, &font_data_size);

        len += fprintf(ctx->out, "%d 0 obj\n", ref);
        len += fprintf(ctx->out, "<<\n");
        len += fprintf(ctx->out, "/Length1 %d\n", ctx->font_data_size);
        len += fprintf(ctx->out, "/Length %d\n", ctx->font_data_size);
        len += fprintf(ctx->out, ">>\n");
        len += fprintf(ctx->out, "stream\n");

        for (int i = 0; i < ctx->font_data_size; i++) {
            len += fprintf(ctx->out, "%c", ctx->font_data[i]);
        }

        len += fprintf(ctx->out, "\n");   // NEW-1
        len += fprintf(ctx->out, "endstream\n");
        len += fprintf(ctx->out, "endobj\n");

        offset  += len;
        xrefs[ref] = offset;
    }

    xref_size   = ref + 1;
    xref_offset = offset;

    // XREF
    fprintf(ctx->out, "%s\n", "xref");
    fprintf(ctx->out, "0 %d\n", xref_size);
    fprintf(ctx->out, "%s\n", "0000000000 65535 f ");

    for (size_t i = 0; i < ref; i++) {
        fprintf(ctx->out, "%010d 00000 n \n", xrefs[i]);
    }

    // TRAILER
    fprintf(ctx->out, "trailer << /Root %d 0 R /Size %d >>\n", root_ref, xref_size);
    fprintf(ctx->out, "startxref\n");
    fprintf(ctx->out, "%d\n", xref_offset);

    // EOF
    fprintf(ctx->out, "%%%%EOF\n");       // '%%EOF': first '%' for fprint only (!)

    return 0;
}

static int run_pdf(run_pdf_config_t* config, char* data, size_t size) {
    //fprintf(stderr, ">> run_pdf\n");
    
    if (size == 0 || !data) {
        fprintf(stderr, "%s: No input data\n", prog_name);
        return 1;
    }

    run_pdf_context_t ctx;
    int error = lib_pdf_ctx_init(config, &ctx);
    if (error != 0) {
        fprintf(stderr, "%s: Initialization error\n", prog_name);
        return error;
    }

    ctx.data = data;
    ctx.size = size;

    return lib_pdf_document(&ctx);
}

static const char* lib_get_font_family(const char* name) {
    if (!name) {
        return NULL;
    }
    if (lib_stricmp(name, "Times New Roman") == 0) {
        return "Times";
    }
    return name;
}

static size_t lib_get_fonts_size() {
  return sizeof(lib_fonts) / sizeof(lib_font_info_t);
}

static lib_font_info_t lib_get_font_info(lib_font_t* font) {
    
    lib_font_info_t res;
    res.family = NULL;
    res.name   = NULL;
    res.bold   = false;
    res.italic = false;

    if (!font || !(font->name)) {
        return res;
    }

    lib_font_info_t cur;
    const char* family = lib_get_font_family(font->name);
    bool bold   = lib_doc_has_bold(font->style);
    bool italic = lib_doc_has_italic(font->style);
    size_t size = lib_get_fonts_size();

    // fprintf(stderr, "\n");
    // fprintf(stderr, ">>>      family: %s\n", family);
    // fprintf(stderr, ">>>      bold  : %s\n", bold   ? "true" : "false");
    // fprintf(stderr, ">>>      italic: %s\n", italic ? "true" : "false");
    // fprintf(stderr, ">>>        size: %d\n", size);

    for (size_t i = 0; i < size; i++) {
        cur = lib_fonts[i];

        // fprintf(stderr, "\n");
        // fprintf(stderr, ">>>cur.family  : %s\n", cur.family);
        // fprintf(stderr, ">>>cur.name    : %s\n", cur.name);
        // fprintf(stderr, ">>>cur.bold    : %s\n", cur.bold   ? "true" : "false");
        // fprintf(stderr, ">>>cur.italic  : %s\n", cur.italic ? "true" : "false");

        if (lib_stricmp(cur.family, family) == 0) {
            // fprintf(stderr, ">>>        find: %s\n", family);
            if (cur.bold == bold && cur.italic == italic) {
                // fprintf(stderr, ">>>        fcur: %s\n", family);
                return cur;
            } else if (!cur.bold && !cur.italic) {
                res = cur; 
            }
        }
    }
    // fprintf(stderr, ">>>        fres: %s\n", family);
    return res;
}

// PDF Format structure
// https://medium.com/@jberkenbilt/the-structure-of-a-pdf-file-6f08114a58f6

// PDF Blog
// https://github.com/jberkenbilt/pdf-text-blog/tree/a6342d96a953d222a6bcd0bd0408615d66e6646b

// PDF Succinctly
// https://www.syncfusion.com/succinctly-free-ebooks/pdf/conceptual-overview
// https://www.syncfusion.com/succinctly-free-ebooks/pdf/text-operators

// Multi line
//
// 4 0 obj<</Length 84>>stream
// BT 150 700 Td /F0 32 Tf 30 TL(FIRST LINE)' T*(Second line)' (Third line)' ET
// endstream endobj
//
// https://stackoverflow.com/questions/17279712/what-is-the-smallest-possible-valid-pdf

// PDF
// https://habr.com/ru/articles/69568/

// RTF
// https://habr.com/ru/articles/70119/

// DOC, WCBFF
// https://habr.com/ru/articles/72745/

// DOCX, ODT
// https://habr.com/ru/articles/69417/
