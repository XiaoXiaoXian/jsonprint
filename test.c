#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "jsonprint.h"

void test_basic_integers( void ){
    int a = -123, b = 456, c = 0;
    char buffer[128];
    char * result = jsonprint_init( buffer, sizeof( buffer ))
        ->begin()
            ->dec_signed("a",a)
            ->dec_signed("b",b)
            ->dec_signed("c",c)
        ->end();

    if (result) {
        // {"a":-123,"b":456,"c":0}
        printf("%s\n", result);
    } else {
        printf("jsonprint error: buffer overflow or invalid input\n");
    }
}

void test_all_types( void ){
    int a = -123, b = 456, c = 0;
    float fa = 1.5f, fb = -2.25f, fc = 0.0f;
    const char  stra[32] = {"hello a"};
    const char  strb[32] = {"hello b"};
    int array_a[4] = { 10, 20, 30, 40 };
    float array_fa[4] = { 1.1f, 2.2f, 3.3f, 4.4f };
    const char *array_str[2] = { "hello", "json" };

    char buffer[1024];
    char * result = jsonprint_init( buffer, sizeof( buffer ))
        ->begin()
            ->dec_signed("a",a)
            ->dec_signed("b",b)
            ->dec_signed("c",c)
            ->dec_float("fa",fa)
            ->dec_float("fb",fb)
            ->dec_float("fc",fc)
            ->str("stra",stra)
            ->str("strb",strb)
            ->array_dec_signed("array_a",array_a,4)
            ->array_dec_float("array_fa",array_fa,4)
            ->array_str("array_str",array_str,2)
        ->end();

    if (result) {
        // {"a":-123,"b":456,"c":0,"fa":1.5,"fb":-2.2,"fc":0,"stra":"hello a","strb":"hello b","array_a":[10,20,30,40],"array_fa":[1.1,2.2,3.3,4.4],"array_str":["hello","json"]}
        printf("%s\n", result);
    } else {
        printf("jsonprint error: buffer overflow or invalid input\n");
    }
}

void test_error_paths( void ){
    /* Overflow test: tiny buffer.
     * 中间任何一步失败都会把 _error 置位,后续 step 返回 NULL,
     * end() 看到 _error 也会返回 NULL。 */
    int a=1, b=2, c=3, d=4;
    char small_buf[8];
    char * r = jsonprint_init(small_buf, sizeof(small_buf))
        ->begin()
            ->dec_signed("a", a)
            ->dec_signed("b", b)
            ->dec_signed("c", c)
            ->dec_signed("d", d)
        ->end();
    printf("overflow: %s\n", r ? "FAIL (no error)" : "OK (NULL returned)");

    /* NULL string test */
    char buf[64];
    char * r2 = jsonprint_init(buf, sizeof(buf))
        ->begin()
            ->str("k", NULL)
        ->end();
    printf("null str: %s\n", r2 ? r2 : "FAIL");

    /* Escaping test */
    const char * msg = "line1\nline2\t\"q\"";
    char * r3 = jsonprint_init(buf, sizeof(buf))
        ->begin()
            ->str("m", msg)
        ->end();
    printf("escape:   %s\n", r3 ? r3 : "FAIL");

}

int main(void) {
    test_basic_integers();
    test_all_types();
    test_error_paths();
    return 0;
}

