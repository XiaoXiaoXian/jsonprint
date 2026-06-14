#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "jsonprint.h"



static jsonprint_t * begin( void );
static char * end( void );
static jsonprint_t * dec_signed( const char * name, int dec );
static jsonprint_t * dec_unsigned( const char * name, unsigned int dec );
static jsonprint_t * dec_string_signed( const char * name, int dec );
static jsonprint_t * dec_string_unsigned( const char * name, unsigned int dec );
static jsonprint_t * dec_float( const char * name, float dec );
static jsonprint_t * str( const char * name, const char * pstr );
static jsonprint_t * object( const char * name, const char * pobject_str );
static jsonprint_t * array_dec_signed( const char * name, int * dec, size_t number );
static jsonprint_t * array_dec_unsigned( const char * name, unsigned int * dec, size_t number );
static jsonprint_t * array_dec_string_signed( const char * name, int * dec, size_t number );
static jsonprint_t * array_dec_string_unsigned( const char * name, unsigned int * dec, size_t number );
static jsonprint_t * array_dec_float( const char * name, float * dec, size_t number );
static jsonprint_t * array_str( const char * name, const char ** pstr, size_t number );

static jsonprint_t _jsonprint = { 
    ._begin = NULL,
    ._current = NULL,
    ._tail = NULL,
    .begin                     = begin,
    .end                       = end,
    .dec_signed                = dec_signed,
    .dec_unsigned              = dec_unsigned,
    .dec_string_signed         = dec_string_signed,
    .dec_string_unsigned       = dec_string_unsigned,
    .dec_float                 = dec_float,
    .str                       = str,
    .object                    = object,
    .array_dec_signed          = array_dec_signed,
    .array_dec_unsigned        = array_dec_unsigned,
    .array_dec_string_signed   = array_dec_string_signed,
    .array_dec_string_unsigned = array_dec_string_unsigned,
    .array_dec_float           = array_dec_float,
    .array_str                 = array_str,
};

static jsonprint_t * begin( void ){
    jsonprint_t * p = &_jsonprint;
    if( !p->_current  ){
        return p;
    }
    *p->_current++ = '{';
    return p;
}
static char * end( void ){
    jsonprint_t * p = &_jsonprint;
    if( !p->_current  ){
        return NULL;
    }
    if( p->_current >= p->_tail){
        p->_begin = NULL;
        p->_current = NULL;
        return NULL;
    }
    *p->_current++ = '}';
    return p->_begin;
}

static jsonprint_t * dec_signed( const char * name, int dec ){
    jsonprint_t * p = &_jsonprint;
    if( !p->_current ){
        return p;
    }
    const char * format = ",\"%s\":%d";
    if( '{' == *(p->_current-1) ){
        format = "\"%s\":%d";
    }
    int n = snprintf(p->_current, p->_tail - p->_current,format, name, dec);
    if( n < 0 ){
        p->_current = NULL;
        p->_begin = NULL;
        return p;
    }
    p->_current += n;

    return p;
}

static jsonprint_t * dec_unsigned( const char * name, unsigned int dec ){
    jsonprint_t * p = &_jsonprint;
    if( !p->_current ){
        return p;
    }
    const char * format = ",\"%s\":%u";
    if( '{' == *(p->_current-1) ){
        format = "\"%s\":%u";
    }
    int n = snprintf(p->_current, p->_tail - p->_current,format, name, dec);
    if( n < 0 ){
        p->_current = NULL;
        p->_begin = NULL;
        return p;
    }
    p->_current += n;

    return p;
}

static jsonprint_t * dec_string_signed( const char * name, int dec ){
    jsonprint_t * p = &_jsonprint;
    if( !p->_current ){
        return p;
    }
    const char * format = ",\"%s\":\"%d\"";
    if( '{' == *(p->_current-1) ){
        format = "\"%s\":\"%d\"";
    }
    int n = snprintf(p->_current, p->_tail - p->_current, format, name, dec);
    if( n < 0 ){
        p->_current = NULL;
        p->_begin = NULL;
        return p;
    }
    p->_current += n;

    return p;
}

static jsonprint_t * dec_string_unsigned( const char * name, unsigned int dec ){
    jsonprint_t * p = &_jsonprint;
    if( !p->_current ){
        return p;
    }
    const char * format = ",\"%s\":\"%u\"";
    if( '{' == *(p->_current-1) ){
        format = "\"%s\":\"%u\"";
    }
    int n = snprintf(p->_current, p->_tail - p->_current, format, name, dec);
    if( n < 0 ){
        p->_current = NULL;
        p->_begin = NULL;
        return p;
    }
    p->_current += n;

    return p;
}

static jsonprint_t * dec_float( const char * name, float dec ){
    jsonprint_t * p = &_jsonprint;
    if( !p->_current ){
        return p;
    }
    const char * format = ",\"%s\":%.2g";
    if( '{' == *(p->_current-1) ){
        format = "\"%s\":%.2g";
    }
    int n = snprintf(p->_current, p->_tail - p->_current, format, name, (double)dec);
    if( n < 0 ){
        p->_current = NULL;
        p->_begin = NULL;
        return p;
    }
    p->_current += n;

    return p;
}

static jsonprint_t * str( const char * name, const char * pstr ){
    jsonprint_t * p = &_jsonprint;
    if( !p->_current ){
        return p;
    }
    if( pstr == NULL ){
        const char * format = ",\"%s\":null";
        if( '{' == *(p->_current-1) ){
            format = "\"%s\":null";
        }
        int n = snprintf(p->_current, p->_tail - p->_current, format, name);
        if( n < 0 ){
            p->_current = NULL;
            p->_begin = NULL;
            return p;
        }
        p->_current += n;
        return p;
    }
    const char * format = ",\"%s\":\"%s\"";
    if( '{' == *(p->_current-1) ){
        format = "\"%s\":\"%s\"";
    }
    int n = snprintf(p->_current, p->_tail - p->_current, format, name, pstr);
    if( n < 0 ){
        p->_current = NULL;
        p->_begin = NULL;
        return p;
    }
    p->_current += n;

    return p;
}
static jsonprint_t * object( const char * name, const char * pobject_str ){
    jsonprint_t * p = &_jsonprint;
    if( !p->_current ){
        return p;
    }
    if( pobject_str == NULL ){
        const char * format = ",\"%s\":null";
        if( '{' == *(p->_current-1) ){
            format = "\"%s\":null";
        }
        int n = snprintf(p->_current, p->_tail - p->_current, format, name);
        if( n < 0 ){
            p->_current = NULL;
            p->_begin = NULL;
            return p;
        }
        p->_current += n;
        return p;
    }
    const char * format = ",\"%s\":%s";
    if( '{' == *(p->_current-1) ){
        format = "\"%s\":%s";
    }
    int n = snprintf(p->_current, p->_tail - p->_current, format, name, pobject_str);
    if( n < 0 ){
        p->_current = NULL;
        p->_begin = NULL;
        return p;
    }
    p->_current += n;

    return p;
}
static jsonprint_t * array_dec_signed( const char * name, int * dec, size_t number ){
    jsonprint_t * p = &_jsonprint;
    if( !p->_current ){
        return p;
    }
    const char * fmt_prefix = ",\"%s\":[";
    if( '{' == *(p->_current-1) ){
        fmt_prefix = "\"%s\":[";
    }
    int n = snprintf(p->_current, p->_tail - p->_current, fmt_prefix, name);
    if( n < 0 ){
        p->_current = NULL;
        p->_begin = NULL;
        return p;
    }
    p->_current += n;

    for( size_t i = 0; i < number; i++ ){
        if( i > 0 ){
            n = snprintf(p->_current, p->_tail - p->_current, ",");
            if( n < 0 ){
                p->_current = NULL;
                p->_begin = NULL;
                return p;
            }
            p->_current += n;
        }
        n = snprintf(p->_current, p->_tail - p->_current, "%d", dec[i]);
        if( n < 0 ){
            p->_current = NULL;
            p->_begin = NULL;
            return p;
        }
        p->_current += n;
    }

    n = snprintf(p->_current, p->_tail - p->_current, "]");
    if( n < 0 ){
        p->_current = NULL;
        p->_begin = NULL;
        return p;
    }
    p->_current += n;

    return p;
}

static jsonprint_t * array_dec_unsigned( const char * name, unsigned int * dec, size_t number ){
    jsonprint_t * p = &_jsonprint;
    if( !p->_current ){
        return p;
    }
    const char * fmt_prefix = ",\"%s\":[";
    if( '{' == *(p->_current-1) ){
        fmt_prefix = "\"%s\":[";
    }
    int n = snprintf(p->_current, p->_tail - p->_current, fmt_prefix, name);
    if( n < 0 ){
        p->_current = NULL;
        p->_begin = NULL;
        return p;
    }
    p->_current += n;

    for( size_t i = 0; i < number; i++ ){
        if( i > 0 ){
            n = snprintf(p->_current, p->_tail - p->_current, ",");
            if( n < 0 ){
                p->_current = NULL;
                p->_begin = NULL;
                return p;
            }
            p->_current += n;
        }
        n = snprintf(p->_current, p->_tail - p->_current, "%u", dec[i]);
        if( n < 0 ){
            p->_current = NULL;
            p->_begin = NULL;
            return p;
        }
        p->_current += n;
    }

    n = snprintf(p->_current, p->_tail - p->_current, "]");
    if( n < 0 ){
        p->_current = NULL;
        p->_begin = NULL;
        return p;
    }
    p->_current += n;

    return p;
}

static jsonprint_t * array_dec_string_signed( const char * name, int * dec, size_t number ){
    jsonprint_t * p = &_jsonprint;
    if( !p->_current ){
        return p;
    }
    const char * fmt_prefix = ",\"%s\":[";
    if( '{' == *(p->_current-1) ){
        fmt_prefix = "\"%s\":[";
    }
    int n = snprintf(p->_current, p->_tail - p->_current, fmt_prefix, name);
    if( n < 0 ){
        p->_current = NULL;
        p->_begin = NULL;
        return p;
    }
    p->_current += n;

    for( size_t i = 0; i < number; i++ ){
        if( i > 0 ){
            n = snprintf(p->_current, p->_tail - p->_current, ",");
            if( n < 0 ){
                p->_current = NULL;
                p->_begin = NULL;
                return p;
            }
            p->_current += n;
        }
        n = snprintf(p->_current, p->_tail - p->_current, "\"%d\"", dec[i]);
        if( n < 0 ){
            p->_current = NULL;
            p->_begin = NULL;
            return p;
        }
        p->_current += n;
    }

    n = snprintf(p->_current, p->_tail - p->_current, "]");
    if( n < 0 ){
        p->_current = NULL;
        p->_begin = NULL;
        return p;
    }
    p->_current += n;

    return p;
}

static jsonprint_t * array_dec_string_unsigned( const char * name, unsigned int * dec, size_t number ){
    jsonprint_t * p = &_jsonprint;
    if( !p->_current ){
        return p;
    }
    const char * fmt_prefix = ",\"%s\":[";
    if( '{' == *(p->_current-1) ){
        fmt_prefix = "\"%s\":[";
    }
    int n = snprintf(p->_current, p->_tail - p->_current, fmt_prefix, name);
    if( n < 0 ){
        p->_current = NULL;
        p->_begin = NULL;
        return p;
    }
    p->_current += n;

    for( size_t i = 0; i < number; i++ ){
        if( i > 0 ){
            n = snprintf(p->_current, p->_tail - p->_current, ",");
            if( n < 0 ){
                p->_current = NULL;
                p->_begin = NULL;
                return p;
            }
            p->_current += n;
        }
        n = snprintf(p->_current, p->_tail - p->_current, "\"%u\"", dec[i]);
        if( n < 0 ){
            p->_current = NULL;
            p->_begin = NULL;
            return p;
        }
        p->_current += n;
    }

    n = snprintf(p->_current, p->_tail - p->_current, "]");
    if( n < 0 ){
        p->_current = NULL;
        p->_begin = NULL;
        return p;
    }
    p->_current += n;

    return p;
}

static jsonprint_t * array_dec_float( const char * name, float * dec, size_t number ){
    jsonprint_t * p = &_jsonprint;
    if( !p->_current ){
        return p;
    }
    const char * fmt_prefix = ",\"%s\":[";
    if( '{' == *(p->_current-1) ){
        fmt_prefix = "\"%s\":[";
    }
    int n = snprintf(p->_current, p->_tail - p->_current, fmt_prefix, name);
    if( n < 0 ){
        p->_current = NULL;
        p->_begin = NULL;
        return p;
    }
    p->_current += n;

    for( size_t i = 0; i < number; i++ ){
        if( i > 0 ){
            n = snprintf(p->_current, p->_tail - p->_current, ",");
            if( n < 0 ){
                p->_current = NULL;
                p->_begin = NULL;
                return p;
            }
            p->_current += n;
        }
        n = snprintf(p->_current, p->_tail - p->_current, "%.2g", (double)dec[i]);
        if( n < 0 ){
            p->_current = NULL;
            p->_begin = NULL;
            return p;
        }
        p->_current += n;
    }

    n = snprintf(p->_current, p->_tail - p->_current, "]");
    if( n < 0 ){
        p->_current = NULL;
        p->_begin = NULL;
        return p;
    }
    p->_current += n;

    return p;
}

static jsonprint_t * array_str( const char * name, const char ** pstr, size_t number ){
    jsonprint_t * p = &_jsonprint;
    if( !p->_current ){
        return p;
    }
    const char * fmt_prefix = ",\"%s\":[";
    if( '{' == *(p->_current-1) ){
        fmt_prefix = "\"%s\":[";
    }
    int n = snprintf(p->_current, p->_tail - p->_current, fmt_prefix, name);
    if( n < 0 ){
        p->_current = NULL;
        p->_begin = NULL;
        return p;
    }
    p->_current += n;

    for( size_t i = 0; i < number; i++ ){
        if( i > 0 ){
            n = snprintf(p->_current, p->_tail - p->_current, ",");
            if( n < 0 ){
                p->_current = NULL;
                p->_begin = NULL;
                return p;
            }
            p->_current += n;
        }
        const char * s = pstr[i] ? pstr[i] : "null";
        n = snprintf(p->_current, p->_tail - p->_current, "\"%s\"", s);
        if( n < 0 ){
            p->_current = NULL;
            p->_begin = NULL;
            return p;
        }
        p->_current += n;
    }

    n = snprintf(p->_current, p->_tail - p->_current, "]");
    if( n < 0 ){
        p->_current = NULL;
        p->_begin = NULL;
        return p;
    }
    p->_current += n;

    return p;
}

jsonprint_t * jsonprint_init(  void * buffer, size_t size){
    _jsonprint._begin   = (char *) buffer;
    _jsonprint._tail    = (char *) buffer + size - 1;
    _jsonprint._current = (char *) buffer;
    memset(buffer,0,size);
    return &_jsonprint;
}
