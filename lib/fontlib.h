#ifndef PLAZMA_LIB_FONT_H
#define PLAZMA_LIB_FONT_H

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>

////////////////////////////////////////////////////////////////////////////

// RAW FONT
typedef struct font_t {
    char name[64];
    bool is_ttf;
    
    // TTF: raw table copies kept for glyph lookups at text-add time
    uint8_t* cmap_data;     // copy of best format-4 cmap subtable
    uint32_t cmap_data_len;
    uint8_t* hmtx_data;     // copy of hmtx table
    uint32_t hmtx_data_len;
    uint16_t num_h_metrics; // from hhea
    int units_per_em;       // from head

    // OBJ
    int index;
    int descriptor_index;   // index of OBJ_font_descriptor
    int cid_font_index;     // index of OBJ_cid_font descendant
} font_t;

// RAW CID FONT
typedef struct cid_font_t {
    char font_name[64];
    int default_width;      // /DW: PDF width (thousandths/em) for unlisted glyphs
    uint16_t* glyph_widths; // per-glyph PDF width; num_h_metrics entries
    uint16_t num_h_metrics;

    // OBJ
    int descriptor_index;   // index of OBJ_font_descriptor
} cid_font_t;

// RAW FONT DESCRIPTOR
typedef struct font_descriptor_t {
    char font_name[64];
    int flags;
    float bbox[4];          // [xmin, ymin, xmax, ymax] in 1000/em units
    float italic_angle;
    float ascent;
    float descent;
    float cap_height;
    float stem_v;

    // OBJ
    int stream_index;       // index of OBJ_stream
    //int font_file_index;    // index of stream object with embedded font
} font_descriptor_t;

// PDF Document structure
typedef struct pdf_doc {
    char errstr[128];       // Error string (message)
    int errval;             // Error value
    float width;            // PDF Document width
    float height;           // PDF Document height

    font_t* font;
    cid_font_t* cid_font;
    font_descriptor_t* font_descriptor;

    uint8_t* font_data;
    size_t font_data_len;

    //struct flexarray objects;
    //struct pdf_object *current_font;
    //struct pdf_object *last_objects[OBJ_count];
    //struct pdf_object *first_objects[OBJ_count];
} pdf_doc;

static uint16_t ttf_be16(const uint8_t* p);

static uint32_t ttf_be32(const uint8_t* p);

static int16_t ttf_bes16(const uint8_t* p);

static void ttf_extract_name(const uint8_t* name_table, size_t table_len, char* out, size_t out_len);

static const char* pdf_set_font_ttf(struct pdf_doc* pdf, const char* path);

static const char* pdf_set_font_ttf_file(struct pdf_doc* pdf, FILE *fp, const char* path);

static const uint8_t* ttf_find_table(const uint8_t* data, size_t data_len, const char* tag, uint32_t* table_len);

static const uint8_t* ttf_find_cmap_subtable(const uint8_t* cmap, size_t cmap_len, uint16_t* out_subtable_len);

static uint16_t ttf_hmtx_advance(const uint8_t* hmtx, size_t hmtx_len, uint16_t glyph_id, uint16_t num_h_metrics);

static const char* pdf_set_font_ttf_file(struct pdf_doc* pdf, FILE* fp, const char* path);

////////////////////////////////////////////////////////////////////////////

// Read big-endian values from a byte array (used for TTF parsing)
static uint16_t ttf_be16(const uint8_t *p) {
    return ((uint16_t) p[0] << 8) | p[1];
}

static uint32_t ttf_be32(const uint8_t *p) {
    return ((uint32_t) p[0] << 24) | ((uint32_t) p[1] << 16) |
           ((uint32_t) p[2] << 8) | p[3];
}

static int16_t ttf_bes16(const uint8_t *p) {
    return (int16_t) ttf_be16(p);
}

////////////////////////////////////////////////////////////////////////////

/**
 * Sets an error (value, message) to the PDF Document 
 */
static int pdf_set_err(struct pdf_doc* doc, int errval, const char* buf, ...) {
    va_list ap;
    int len;
    size_t errlen = sizeof(doc->errstr) - 1;

    va_start(ap, buf);
    len = vsnprintf(doc->errstr, errlen, buf, ap);
    va_end(ap);

    if (len < 0) {
        doc->errstr[0] = '\0';
        return errval;
    }

    //errlen = sizeof(doc->errstr) - 1; // WHF
    if (len >= (int) errlen)
        len = (int) errlen;

    doc->errstr[len] = '\0';
    doc->errval = errval;

    return errval;
}

/**
 * Gets an error fro the PDF Document
 */
const char* pdf_get_err(const pdf_doc* pdf, int* errval) {
    if (!pdf)
        return NULL;
    if (pdf->errstr[0] == '\0')
        return NULL;
    if (errval)
        *errval = pdf->errval;
    return pdf->errstr;
}

////////////////////////////////////////////////////////////////////////////

// Extract the PostScript name (nameID 6) from the TTF 'name' table.
static void ttf_extract_name(const uint8_t* name_table, size_t table_len, char* out, size_t out_len) {
    if (!out || out_len == 0)
        return;
    out[0] = '\0';
    if (!name_table || table_len < 6)
        return;
    uint16_t count = ttf_be16(name_table + 2);
    if (count > (table_len - 6) / 12)
        count = (uint16_t)((table_len - 6) / 12);
    uint16_t stringOffset = ttf_be16(name_table + 4);

    for (uint16_t i = 0; i < count; i++) {
        size_t rec_off = 6 + (size_t)i * 12;
        if (rec_off + 12 > table_len)
            break;
        const uint8_t *rec = name_table + rec_off;
        uint16_t platformID = ttf_be16(rec);
        uint16_t nameID = ttf_be16(rec + 6);
        uint16_t length = ttf_be16(rec + 8);
        uint16_t offset = ttf_be16(rec + 10);
        if (nameID != 6) // Only the PostScript name (ID 6)
            continue;
        size_t str_off = stringOffset + offset;
        if (str_off + length > table_len)
            continue;
        const uint8_t *str = name_table + str_off;
        if (platformID == 3) {
            // Windows UTF-16 BE: extract only ASCII characters
            size_t ascii_len = 0;
            size_t safe_length = length;
            if (safe_length > table_len - str_off)
                safe_length = table_len - str_off;
            for (size_t j = 0; j + 1 < safe_length && ascii_len < out_len - 1;
                 j += 2) {
                uint16_t cp = ttf_be16(str + j);
                if (cp < 128)
                    out[ascii_len++] = (char)cp;
            }
            out[ascii_len] = '\0';
            if (ascii_len > 0)
                return;
        } else if (platformID == 1) {
            // Mac Roman: ASCII-compatible
            size_t safe_length = length;
            if (safe_length > table_len - str_off)
                safe_length = table_len - str_off;
            size_t copy_len =
                safe_length < out_len - 1 ? safe_length : out_len - 1;
            memcpy(out, str, copy_len);
            out[copy_len] = '\0';
            return;
        }
    }
}

const char* pdf_set_font_ttf(pdf_doc* pdf, const char* path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        pdf_set_err(pdf, -errno, "Unable to open font file '%s': %s", path, strerror(errno));
        return NULL;
    }
    const char *res = pdf_set_font_ttf_file(pdf, fp, path);
    fclose(fp);
    return res;
}

const char* pdf_set_font_ttf_file(pdf_doc* pdf, FILE* fp, const char* path) {
    uint8_t* font_data;
    size_t font_data_len;

    //struct pdf_object *font_obj, *descriptor_obj, *stream_obj, *cid_obj;

    font_t* font;
    font_descriptor_t* font_descriptor;
    cid_font_t* cid_font;

    int last_font_index = 0;

    uint32_t sfVersion;

    // Tables
    uint32_t head_len = 0, hhea_len = 0, hmtx_len = 0;
    uint32_t cmap_len = 0, os2_len = 0, post_len = 0, name_len = 0;
    const uint8_t *head, *hhea, *hmtx, *cmap, *os2, *post, *name_table;

    uint16_t units_per_em, numberOfHMetrics;
    int16_t xMin, yMin, xMax, yMax;
    uint16_t macStyle;
    int16_t ascender, descender;
    int16_t cap_height_val, ascender_os2, descender_os2;
    uint16_t fs_selection;
    float ascent, descent, cap_height, italic_angle, stem_v;
    int flags;
    char font_name[64];

    // FONT DATA
    fseek(fp, 0, SEEK_END);
    long fsize = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    if (fsize < 0) {
        pdf_set_err(pdf, -errno, "Unable to stat font file '%s': %s", path, strerror(errno));
        return NULL;
    }
    font_data_len = (size_t) fsize;
    font_data = (uint8_t*) malloc(font_data_len);
    if (!font_data) {
        pdf_set_err(pdf, -ENOMEM, "Unable to allocate %zu bytes for font '%s'", font_data_len, path);
        return NULL;
    }
    if (fread(font_data, 1, font_data_len, fp) != font_data_len) {
        free(font_data);
        pdf_set_err(pdf, -EIO, "Unable to read font file '%s'", path);
        return NULL;
    }

    if (font_data_len < 12) {
        free(font_data);
        pdf_set_err(pdf, -EINVAL, "Font file '%s' is too small to be a TrueType font", path);
        return NULL;
    }

    // FONT VERSION
    sfVersion = ttf_be32(font_data);
    // TrueType fonts have sfVersion 0x00010000 or 'true' (0x74727565)
    if (sfVersion != 0x00010000u && sfVersion != 0x74727565u) {
        free(font_data);
        pdf_set_err(pdf, -EINVAL, "File '%s' is not a TrueType font (version 0x%08x)", path, sfVersion);
        return NULL;
    }

    // FONT TABLES
    head = ttf_find_table(font_data, font_data_len, "head", &head_len);
    hhea = ttf_find_table(font_data, font_data_len, "hhea", &hhea_len);
    hmtx = ttf_find_table(font_data, font_data_len, "hmtx", &hmtx_len);
    cmap = ttf_find_table(font_data, font_data_len, "cmap", &cmap_len);
    os2 = ttf_find_table(font_data, font_data_len, "OS/2", &os2_len);
    post = ttf_find_table(font_data, font_data_len, "post", &post_len);
    name_table = ttf_find_table(font_data, font_data_len, "name", &name_len);

    if (!head || head_len < 54 || !hhea || hhea_len < 36 || !hmtx || !cmap) {
        free(font_data);
        pdf_set_err(pdf, -EINVAL, "Font '%s' is missing required TrueType tables", path);
        return NULL;
    }

    // Parse head table
    units_per_em = ttf_be16(head + 18);
    xMin = ttf_bes16(head + 36);
    yMin = ttf_bes16(head + 38);
    xMax = ttf_bes16(head + 40);
    yMax = ttf_bes16(head + 42);
    macStyle = ttf_be16(head + 44);
    if (units_per_em == 0) {
        free(font_data);
        pdf_set_err(pdf, -EINVAL, "Font '%s' has zero units_per_em", path);
        return NULL;
    }

    // Parse hhea table
    ascender = ttf_bes16(hhea + 4);
    descender = ttf_bes16(hhea + 6);
    numberOfHMetrics = ttf_be16(hhea + 34);

    // Parse OS/2 table (optional, provides better metrics when available)
    cap_height_val = 0;
    ascender_os2 = 0;
    descender_os2 = 0;
    fs_selection = 0;
    if (os2 && os2_len >= 78) {
        uint16_t os2_version = ttf_be16(os2);
        fs_selection = ttf_be16(os2 + 62);
        ascender_os2 = ttf_bes16(os2 + 68);  // sTypoAscender
        descender_os2 = ttf_bes16(os2 + 70); // sTypoDescender
        if (os2_version >= 2 && os2_len >= 90)
            cap_height_val = ttf_bes16(os2 + 88); // sCapHeight
    }

    // Compute ascent, descent, cap height in PDF units (1000/em)
    ascent = (float) (ascender_os2 != 0 ? ascender_os2 : ascender) * 1000.0f / (float) units_per_em;
    descent = (float) (descender_os2 != 0 ? descender_os2 : descender) * 1000.0f / (float) units_per_em;
    cap_height = cap_height_val != 0 ? (float) cap_height_val * 1000.0f / (float) units_per_em : ascent * 0.7f;

    // Parse post table for italic angle (16.16 fixed-point)
    italic_angle = 0.0f;
    if (post && post_len >= 12) {
        int32_t ia_fixed = (int32_t) ttf_be32(post + 4);
        italic_angle = (float) ia_fixed / 65536.0f;
    }

    // Compute font descriptor flags
    // Bit 6 (value 32): Nonsymbolic -- standard latin font
    // Bit 7 (value 64): Italic
    // Bit 1 (value  1): FixedPitch
    flags = 32; // Nonsymbolic
    if ((macStyle & 2u) || (fs_selection & 1u) || italic_angle != 0.0f)
        flags |= 64; // Italic
    if (post && post_len >= 16 && ttf_be32(post + 12))
        flags |= 1; // FixedPitch

    // Approximate StemV (vertical stem width) from weight
    stem_v = (macStyle & 1u) ? 120.0f : 80.0f;

    // Extract PostScript name from the name table, fall back to filename
    font_name[0] = '\0';
    if (name_table && name_len > 0)
        ttf_extract_name(name_table, (size_t)name_len, font_name, sizeof(font_name));

    if (font_name[0] == '\0') {
        const char *base = strrchr(path, '/');
        const char *name_src = base ? base + 1 : path;
        strncpy(font_name, name_src, sizeof(font_name) - 1);
        font_name[sizeof(font_name) - 1] = '\0';
        char *dot = strrchr(font_name, '.');
        if (dot)
            *dot = '\0';
    }
    /* The name is written out as a PDF name object */
    for (char *p = font_name; *p; p++)
        if (*p <= ' ' || *p > '~' || strchr("()<>[]{}/%#", *p))
            *p = '_';

    // Check whether this TTF font has already been loaded (reuse if so)
    // OHA-1-BEGIN
    //for (struct pdf_object *obj = pdf_find_first_object(pdf, OBJ_font); obj;
    //     obj = obj->next) {
    //    if (obj->font.is_ttf && strcmp(obj->font.name, font_name) == 0) {
    //        free(font_data);
    //        pdf->current_font = obj;
    //        return obj->font.name;
    //    }
    //    last_font_index = obj->font.index;
    //}
    //OHA-1-END

    // Find the best cmap format-4 subtable and make a copy for runtime
    // lookups
    uint16_t cmap_subtable_len = 0;
    const uint8_t* cmap_subtable = ttf_find_cmap_subtable(cmap, (size_t) cmap_len, &cmap_subtable_len);

    if (!cmap_subtable || cmap_subtable_len == 0 ||
        cmap_subtable_len > font_data_len) {
        free(font_data);
        pdf_set_err(pdf, -EINVAL, "Font '%s' has no usable cmap subtable", path);
        return NULL;
    }

    uint8_t* cmap_copy = (uint8_t*) malloc(cmap_subtable_len);
    if (!cmap_copy) {
        free(font_data);
        pdf_set_err(pdf, -ENOMEM, "Unable to allocate cmap subtable for font '%s'", path);
        return NULL;
    }

    // ensure subtable fits in cmap bounds safely before blind copy
    if (cmap_subtable_len > (cmap + cmap_len) - cmap_subtable) {
        free(cmap_copy);
        free(font_data);
        pdf_set_err(pdf, -EINVAL, "Font '%s' cmap subtable length invalid", path);
        return NULL;
    }
    memcpy(cmap_copy, cmap_subtable, cmap_subtable_len);

    if (hmtx_len == 0 || hmtx_len > font_data_len) {
        free(cmap_copy);
        free(font_data);
        pdf_set_err(pdf, -EINVAL, "Font '%s' has invalid hmtx_len", path);
        return NULL;
    }

    // Make a copy of the hmtx table for runtime advance-width lookups
    uint8_t* hmtx_copy = (uint8_t*) malloc(hmtx_len);
    if (!hmtx_copy) {
        free(cmap_copy);
        free(font_data);
        pdf_set_err(pdf, -ENOMEM, "Unable to allocate hmtx table for font '%s'", path);
        return NULL;
    }
    memcpy(hmtx_copy, hmtx, hmtx_len);

    // Build the glyph-width array for the CIDFont /W entry.
    // Widths are in PDF thousandths-of-em units.  We store one entry per
    // glyph ID in 0..numberOfHMetrics-1; glyphs beyond that share the last
    // advance width (/DW).
    if (numberOfHMetrics == 0 || numberOfHMetrics > font_data_len / 2) {
        free(hmtx_copy);
        free(cmap_copy);
        free(font_data);
        pdf_set_err(pdf, -EINVAL, "Font '%s' has invalid numberOfHMetrics", path);
        return NULL;
    }

    uint16_t* glyph_widths = (uint16_t*) calloc(numberOfHMetrics, sizeof(uint16_t));
    if (!glyph_widths) {
        free(hmtx_copy);
        free(cmap_copy);
        free(font_data);
        pdf_set_err(pdf, -ENOMEM, "Unable to allocate glyph widths for font '%s'", path);
        return NULL;
    }

    for (uint16_t g = 0; g < numberOfHMetrics; g++) {
        uint16_t advance = ttf_hmtx_advance(hmtx, hmtx_len, g, numberOfHMetrics);
        glyph_widths[g] = (uint16_t) ((unsigned) advance * 1000u / (unsigned) units_per_em);
    }
    // Default width = advance of the last hmtx entry (applies to all glyphs
    // beyond numberOfHMetrics)
    int default_width = (int) glyph_widths[numberOfHMetrics - 1];

    // Create the embedded font file stream
    // OHA-2-BEGIN
    //stream_obj = pdf_add_object(pdf, OBJ_stream);
    //if (!stream_obj) {
    //    free(glyph_widths);
    //    free(hmtx_copy);
    //    free(cmap_copy);
    //    free(font_data);
    //    return NULL;
    //}
    //dstr_printf(&stream_obj->stream.stream,
    //           "<<\r\n"
    //            "  /Length %zu\r\n"
    //           "  /Length1 %zu\r\n"
    //            ">>stream\r\n",
    //            font_data_len, font_data_len);
    //if (dstr_append_data(&stream_obj->stream.stream, font_data,
    //                     font_data_len) < 0) {
    //    free(glyph_widths);
    //    free(hmtx_copy);
    //    free(cmap_copy);
    //    free(font_data);
    //    pdf_set_err(pdf, -ENOMEM, "Unable to allocate font stream data");
    //    return NULL;
    //}
    //dstr_append(&stream_obj->stream.stream, "\r\nendstream\r\n");
    //free(font_data);
    //OHA-2-END

    // Create the font descriptor object
    //OHA-3-BEGIN
    //descriptor_obj = pdf_add_object(pdf, OBJ_font_descriptor);
    font_descriptor = (font_descriptor_t*) malloc(sizeof(font_descriptor_t));
    if (!font_descriptor) {
        free(glyph_widths);
        free(hmtx_copy);
        free(cmap_copy);
        free(font_data);
        return NULL;
    }

    strncpy(font_descriptor->font_name, font_name, sizeof(font_descriptor->font_name) - 1);
    font_descriptor->font_name[sizeof(font_descriptor->font_name) - 1] = '\0';

    font_descriptor->flags = flags;
    font_descriptor->bbox[0] = (float) xMin * 1000.0f / (float) units_per_em;
    font_descriptor->bbox[1] = (float) yMin * 1000.0f / (float) units_per_em;
    font_descriptor->bbox[2] = (float) xMax * 1000.0f / (float) units_per_em;
    font_descriptor->bbox[3] = (float) yMax * 1000.0f / (float) units_per_em;

    font_descriptor->italic_angle = italic_angle;
    font_descriptor->ascent = ascent;
    font_descriptor->descent = descent;
    font_descriptor->cap_height = cap_height;
    font_descriptor->stem_v = stem_v;

    //descriptor_obj->font_file_index = stream_obj->index;
    //OHA-3-END

    // Create the CIDFont (Type2) descendant object
    //OHA-4-BEGIN
    //cid_obj = pdf_add_object(pdf, OBJ_cid_font);
    cid_font = (cid_font_t*) malloc(sizeof(cid_font_t));
    if (!cid_font) {
        free(font_descriptor);
        free(glyph_widths);
        free(hmtx_copy);
        free(cmap_copy);
        free(font_data);
        return NULL;
    }

    strncpy(cid_font->font_name, font_name, sizeof(cid_font->font_name) - 1);
    cid_font->font_name[sizeof(cid_font->font_name) - 1] = '\0';\

    cid_font->default_width = default_width;
    cid_font->glyph_widths = glyph_widths;
    cid_font->num_h_metrics = numberOfHMetrics;
    //cid_obj->descriptor_index = descriptor_obj->index;
    
    // Create the Type0 (composite) font dictionary object
    //font_obj = pdf_add_object(pdf, OBJ_font);
    font = (font_t*) malloc(sizeof(font_t));
    if (!font) {
        free(cid_font);
        free(font_descriptor);
        free(glyph_widths);
        free(hmtx_copy);
        free(cmap_copy);
        free(font_data);
        return NULL;
    }

    strncpy(font->name, font_name, sizeof(font->name) - 1);
    font->name[sizeof(font->name) - 1] = '\0';

    font->is_ttf = true;
    font->cmap_data = cmap_copy;
    font->cmap_data_len = cmap_subtable_len;
    font->hmtx_data = hmtx_copy;
    font->hmtx_data_len = hmtx_len;
    font->num_h_metrics = numberOfHMetrics;
    font->units_per_em = units_per_em;

    //font->index = last_font_index + 1;
    //font->descriptor_index = descriptor_obj->index;
    //font->cid_font_index = cid_obj->index;

    //pdf->current_font = font_obj;
    //OHA-3-END

    pdf->cid_font        = cid_font;
    pdf->font            = font;
    pdf->font_descriptor = font_descriptor;
    pdf->font_data       = font_data;
    pdf->font_data_len   = font_data_len;

    return font->name;
   
}

////////////////////////////////////////////////////////////////////////////

// Find a table in a TrueType font file by its 4-byte tag.
// Returns a pointer to the table data and optionally sets *table_len.
static const uint8_t *ttf_find_table(const uint8_t *data, size_t data_len, const char *tag, uint32_t *table_len) {
    if (data_len < 12)
        return NULL;
    uint16_t numTables = ttf_be16(data + 4);
    if (numTables > (data_len - 12) / 16)
        numTables = (uint16_t)((data_len - 12) / 16);
    for (uint16_t i = 0; i < numTables; i++) {
        if ((size_t)(12 + ((size_t)i + 1) * 16) > data_len)
            break;
        const uint8_t *entry = data + 12 + (size_t)i * 16;
        if (memcmp(entry, tag, 4) == 0) {
            uint32_t offset = ttf_be32(entry + 8);
            uint32_t length = ttf_be32(entry + 12);
            if ((size_t)offset + length > data_len)
                return NULL;
            if (table_len)
                *table_len = length;
            return data + offset;
        }
    }
    return NULL;
}

// Look up Glyph ID in a format-4 cmap subtable.
// The `subtable` pointer must point directly to the start of a format-4
// subtable (i.e., ttf_be16(subtable) == 4).
static uint16_t ttf_cmap_subtable_lookup(const uint8_t *subtable, size_t subtable_len, uint32_t unicode) {
    if (!subtable || subtable_len < 14)
        return 0;

    uint16_t segCountX2 = ttf_be16(subtable + 6);
    uint16_t segCount = segCountX2 / 2;
    const uint8_t *endCounts = subtable + 14;
    const uint8_t *startCounts = endCounts + segCountX2 + 2;
    const uint8_t *idDeltas = startCounts + segCountX2;
    const uint8_t *idRangeOffsets = idDeltas + segCountX2;

    if (14 + (size_t)segCountX2 * 4 + 2 > subtable_len)
        return 0;

    for (uint16_t i = 0; i < segCount; i++) {
        uint16_t endCount = ttf_be16(endCounts + (size_t)i * 2);
        if (unicode > endCount)
            continue;
        uint16_t startCount = ttf_be16(startCounts + (size_t)i * 2);
        if (unicode < startCount)
            return 0; // No segment covers this codepoint
        int16_t idDelta = ttf_bes16(idDeltas + (size_t)i * 2);
        uint16_t idRangeOffset = ttf_be16(idRangeOffsets + (size_t)i * 2);

        uint16_t glyphId;
        if (idRangeOffset == 0) {
            glyphId =
                (uint16_t)((unicode + (uint32_t)(uint16_t)idDelta) & 0xFFFFu);
        } else {
            const uint8_t *ptr = idRangeOffsets + (size_t)i * 2 +
                                 idRangeOffset +
                                 (size_t)(unicode - startCount) * 2;
            if (ptr < subtable || ptr + 2 > subtable + subtable_len)
                return 0;
            glyphId = ttf_be16(ptr);
            if (glyphId == 0)
                return 0;
            glyphId =
                (uint16_t)((glyphId + (uint32_t)(uint16_t)idDelta) & 0xFFFFu);
        }
        return glyphId;
    }
    return 0;
}

// Find the best format-4 cmap subtable in a full cmap table.
// Returns a pointer to the subtable start (within `cmap`), and sets
// `*out_subtable_len` to the length given in the subtable header.
// Returns NULL if no suitable subtable is found.
static const uint8_t* ttf_find_cmap_subtable(const uint8_t* cmap, size_t cmap_len, uint16_t* out_subtable_len) {
    if (!cmap || cmap_len < 4)
        return NULL;
    uint16_t numTables = ttf_be16(cmap + 2);
    if (numTables > (cmap_len - 4) / 8)
        numTables = (uint16_t)((cmap_len - 4) / 8);
    const uint8_t *best_subtable = NULL;
    int best_priority = -1;

    for (uint16_t i = 0; i < numTables; i++) {
        size_t rec_off = 4 + (size_t)i * 8;
        if (rec_off + 8 > cmap_len)
            break;
        const uint8_t *rec = cmap + rec_off;
        uint16_t platformID = ttf_be16(rec);
        uint16_t platEncID = ttf_be16(rec + 2);
        uint32_t subtable_offset = ttf_be32(rec + 4);
        if ((size_t)subtable_offset + 4 > cmap_len)
            continue;
        const uint8_t *sub = cmap + subtable_offset;
        uint16_t fmt = ttf_be16(sub);
        if (fmt != 4)
            continue; // Only format 4 is supported

        int priority;
        if (platformID == 3 && platEncID == 1)
            priority = 3; // Windows Unicode BMP - preferred
        else if (platformID == 0 && (platEncID == 3 || platEncID == 4))
            priority = 2; // Unicode BMP
        else if (platformID == 0)
            priority = 1; // Other Unicode
        else if (platformID == 1 && platEncID == 0)
            priority = 0; // Mac Roman fallback
        else
            continue;

        if (priority > best_priority) {
            best_priority = priority;
            best_subtable = sub;
        }
    }
    if (!best_subtable)
        return NULL;
    if (out_subtable_len)
        *out_subtable_len = ttf_be16(best_subtable + 2);
    return best_subtable;
}

// Get the advance width of a glyph from the hmtx table.
static uint16_t ttf_hmtx_advance(const uint8_t* hmtx, size_t hmtx_len, uint16_t glyph_id, uint16_t num_h_metrics) {
    if (!hmtx || num_h_metrics == 0)
        return 0;
    if (glyph_id < num_h_metrics) {
        size_t offset = (size_t)glyph_id * 4;
        if (offset + 2 > hmtx_len)
            return 0;
        return ttf_be16(hmtx + offset);
    }
    // Glyphs past numberOfHMetrics share the last advance width
    size_t offset = (size_t)(num_h_metrics - 1) * 4;
    if (offset + 2 > hmtx_len)
        return 0;
    return ttf_be16(hmtx + offset);
}

////////////////////////////////////////////////////////////////////////////

#endif // PLAZMA_LIB_FONT_H
