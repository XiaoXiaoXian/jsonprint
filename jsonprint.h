#ifndef __JSONPRINT__H__
#define __JSONPRINT__H__

#include <stdint.h>
#include <stddef.h>

/* ============================================================
 *  jsonprint - 嵌入式友好的 JSON 序列化器
 *  ----------------------------------------------------------
 *  特性:
 *    - 链式 API (fluent interface),调用方代码可读性高
 *    - 单例句柄,无动态内存分配,适合 MCU/裸机/嵌入式场景
 *    - 调用方提供 buffer,本模块仅写入,不申请/释放内存
 *    - 类型严格:
 *        dec_signed        int     -> JSON number  (如 -123)
 *        dec_unsigned      uint    -> JSON number  (如 123)
 *        dec_string_signed int     -> JSON string  (如 "-123",带引号)
 *        dec_string_unsigned uint  -> JSON string  (如 "123",带引号)
 *        dec_float         float   -> JSON number  (如 1.5,%.2g)
 *        str               cstr    -> JSON string  (NULL 序列化为 null)
 *    - 数组变体:把上述类型的 C 数组序列化为 JSON 数组
 *  ----------------------------------------------------------
 *  典型用法:
 *    char buf[1024];
 *    char * json = jsonprint_init(buf, sizeof(buf))
 *        ->begin()
 *            ->dec_signed("a", a)
 *            ->str("name", name)
 *            ->array_dec_float("vals", vals, 4)
 *        ->end();
 *    if (json) printf("%s\n", json);
 *  ----------------------------------------------------------
 *  错误处理:
 *    - 中间任意方法遇到 snprintf 编码失败会进入"错误态":
 *        _begin = NULL; _current = NULL;
 *    - 错误态后所有非 end() 方法直接 no-op 返回 _jsonprint 句柄,
 *      以保证链式调用 this 永远非 NULL
 *    - end() 是唯一会返回 NULL 给调用方的函数
 *    - 缓冲区溢出 (snprintf 返回值 >= 剩余空间) 也按错误态处理
 *  ----------------------------------------------------------
 *  线程安全:
 *    - 内部使用 static 句柄,实例化为单例,非线程安全
 *    - 一次只允许一个输出流程
 * ============================================================ */

typedef struct jsonprint_t jsonprint_t;

struct jsonprint_t {
    char * _begin;   /* buffer 起始地址(由 jsonprint_init 设置) */
    char * _current; /* 下一个可写位置;错误态下为 NULL */
    char * _tail;    /* buffer 写终止位置(末字节之后 - 1) */

    /**
     * @brief 在 buffer 起始处写入 JSON 左花括号 '{'
     * @return 始终返回 &jsonprint(句柄),便于链式调用
     * @note  必须在 jsonprint_init 之后、其他写入方法之前调用
     *        内部维护一个"首项标志":首次写入的字段不会自动加 ','
     */
    jsonprint_t * (*begin)( void );

    /**
     * @brief 在 buffer 末尾写入 JSON 右花括号 '}' 并返回结果字符串
     * @return 成功返回 buffer 起始地址(以 '\0' 结尾的 C 字符串);
     *         失败(此前任意方法出错,或写入越界)返回 NULL
     * @note  这是必须调用的收尾方法,对应 begin()
     */
    char * (*end)(void);

    /**
     * @brief 写入一个有符号整数字段
     * @param name  字段名(以 '\0' 结尾的 C 字符串字面量)
     * @param dec   有符号整数值
     * @return 句柄,出错时进入错误态并返回句柄
     * @note  序列化为 "name":123(无引号,JSON number)
     */
    jsonprint_t * (*dec_signed)( const char * name, int dec );

    /**
     * @brief 写入一个无符号整数字段
     * @param name  字段名
     * @param dec   无符号整数值
     * @return 句柄
     * @note  序列化为 "name":123(JSON number,使用 %u)
     */
    jsonprint_t * (*dec_unsigned)( const char * name, unsigned int dec );

    /**
     * @brief 把一个有符号整数序列化为 JSON 字符串(带引号)
     * @param name  字段名
     * @param dec   有符号整数值
     * @return 句柄
     * @note  序列化为 "name":"-123"(数字被引号包成字符串,
     *        适用场景:某些只接受字符串的协议/字段)
     */
    jsonprint_t * (*dec_string_signed)( const char * name, int dec );

    /**
     * @brief 把一个无符号整数序列化为 JSON 字符串(带引号)
     * @param name  字段名
     * @param dec   无符号整数值
     * @return 句柄
     * @note  序列化为 "name":"123"
     */
    jsonprint_t * (*dec_string_unsigned)( const char * name, unsigned int dec );

    /**
     * @brief 写入一个浮点数字段
     * @param name  字段名
     * @param dec   浮点数值(float,内部提升为 double 计算)
     * @return 句柄
     * @note  使用 "%.2g" 格式(最多 2 位有效数字,自动去掉末尾 0)
     *        序列化为 "name":1.5
     */
    jsonprint_t * (*dec_float)( const char * name, float dec );

    /**
     * @brief 写入一个字符串字段
     * @param name  字段名
     * @param pstr  字符串内容;若为 NULL 则序列化为 JSON null(无引号)
     * @return 句柄
     * @note  序列化为 "name":"value" 或 "name":null
     * @warning 不对 pstr 内容做转义;若字符串含 "、\、控制字符
     *          等,可能产生非合法 JSON,需由调用方保证
     */
    jsonprint_t * (*str)( const char * name, const char * pstr );

    /**
     * @brief 写入一个对象
     * @param name  字段名
     * @param pobject_str  字符串内容;若为 NULL 则序列化为 JSON null(无引号)
     * @return 句柄
     * @note  序列化为 "name":"value" 或 "name":null
     * @warning 不对 pobject_str 内容做转义;若字符串含 "、\、控制字符
     *          等,可能产生非合法 JSON,需由调用方保证
     */    
    jsonprint_t * (*object)( const char * name, const char * pobject_str );
    /**
     * @brief 写入一个有符号整数数组字段
     * @param name   字段名
     * @param dec    数组首地址
     * @param number 数组元素个数
     * @return 句柄
     * @note  序列化为 "name":[1,2,3,4]
     */
    jsonprint_t * (*array_dec_signed)( const char * name, int * dec, size_t number );

    /**
     * @brief 写入一个无符号整数数组字段
     * @param name   字段名
     * @param dec    数组首地址
     * @param number 数组元素个数
     * @return 句柄
     * @note  序列化为 "name":[1,2,3,4](%u)
     */
    jsonprint_t * (*array_dec_unsigned)( const char * name, unsigned int * dec, size_t number );

    /**
     * @brief 写入一个被序列化为 JSON 字符串数组的有符号整数数组
     * @param name   字段名
     * @param dec    数组首地址
     * @param number 数组元素个数
     * @return 句柄
     * @note  序列化为 "name":["1","2","3"](每个数字带引号)
     */
    jsonprint_t * (*array_dec_string_signed)( const char * name, int * dec, size_t number );

    /**
     * @brief 写入一个被序列化为 JSON 字符串数组的无符号整数数组
     * @param name   字段名
     * @param dec    数组首地址
     * @param number 数组元素个数
     * @return 句柄
     * @note  序列化为 "name":["1","2","3"](%u)
     */
    jsonprint_t * (*array_dec_string_unsigned)( const char * name, unsigned int * dec, size_t number );

    /**
     * @brief 写入一个浮点数数组字段
     * @param name   字段名
     * @param dec    数组首地址
     * @param number 数组元素个数
     * @return 句柄
     * @note  序列化为 "name":[1.1,2.2](%.2g)
     */
    jsonprint_t * (*array_dec_float)( const char * name, float * dec, size_t number );

    /**
     * @brief 写入一个字符串数组字段
     * @param name   字段名
     * @param pstr   字符串指针数组
     * @param number 数组元素个数
     * @return 句柄
     * @note  序列化为 "name":["a","b"];元素若为 NULL 则输出 null
     * @warning 不做转义
     */
    jsonprint_t * (*array_str)( const char * name, const char ** pstr, size_t number );

};

#define to_string( name ) ( #name )
#define to_pair( name ) ( #name ) , (name)
/**
 * @brief 初始化 jsonprint 句柄并绑定到指定 buffer
 * @param buffer 调用方提供的写入缓冲区(可读/可写)
 * @param size   缓冲区字节数(本模块会预留 1 字节给 end() 的 '\0')
 * @return jsonprint 句柄,可直接链式调用 ->begin() 开始输出
 * @note  本函数不修改 buffer 内容;buffer 原有数据保持不变
 *        内部单例,每次调用会重置写入位置到 buffer 起始
 */
jsonprint_t * jsonprint_init( void * buffer, size_t size);

#endif
