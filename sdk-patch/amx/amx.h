/*
 * amx.h  –  Minimal AMX header for open.mp CEF component compilation.
 *
 * Full AMX source: https://github.com/pawn-lang/pawn
 * This file contains only the declarations required by pawn.hpp / open.mp SDK.
 */

#ifndef AMX_H_INCLUDED
#define AMX_H_INCLUDED

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* cell type ---------------------------------------------------------------- */
#if !defined PAWN_CELL_SIZE
  #define PAWN_CELL_SIZE 32
#endif

#if PAWN_CELL_SIZE == 32
  typedef int32_t  cell;
  typedef uint32_t ucell;
#elif PAWN_CELL_SIZE == 64
  typedef int64_t  cell;
  typedef uint64_t ucell;
#else
  #error Unsupported PAWN_CELL_SIZE
#endif

typedef float REAL;

/* float <-> cell conversion helpers */
static inline cell  amx_ftoc(float f) { union { float f; cell c; } u; u.f = f; return u.c; }
static inline float amx_ctof(cell c)  { union { cell c; float f; } u; u.c = c; return u.f; }

/* AMX error codes ---------------------------------------------------------- */
#define AMX_ERR_NONE         0
#define AMX_ERR_EXIT         1
#define AMX_ERR_ASSERT       2
#define AMX_ERR_STACKERR     3
#define AMX_ERR_BOUNDS       4
#define AMX_ERR_MEMACCESS    5
#define AMX_ERR_INVINSTR     6
#define AMX_ERR_STACKLOW     7
#define AMX_ERR_HEAPLOW      8
#define AMX_ERR_CALLBACK     9
#define AMX_ERR_NATIVE      10
#define AMX_ERR_DIVIDE      11
#define AMX_ERR_SLEEP       12
#define AMX_ERR_INVSTATE    13
#define AMX_ERR_MEMORY      16
#define AMX_ERR_FORMAT      17
#define AMX_ERR_VERSION     18
#define AMX_ERR_NOTFOUND    19
#define AMX_ERR_INDEX       20
#define AMX_ERR_DEBUG       21
#define AMX_ERR_INIT        22
#define AMX_ERR_USERDATA    23
#define AMX_ERR_INIT_JIT    24
#define AMX_ERR_PARAMS      25
#define AMX_ERR_DOMAIN      26
#define AMX_ERR_GENERAL     27

/* calling convention ------------------------------------------------------- */
#if defined _WIN32 || defined __WIN32__
  #define AMXAPI        __stdcall
  #define AMXEXPORT     __declspec(dllexport)
#else
  #define AMXAPI
  #define AMXEXPORT     __attribute__((visibility("default")))
#endif

/* AMX_NATIVE_CALL – convention for native functions */
#define AMX_NATIVE_CALL

/* AMX structures ----------------------------------------------------------- */
struct tagAMX;
typedef struct tagAMX AMX;

typedef cell (AMXAPI *AMX_NATIVE)(AMX* amx, cell* params);
typedef int  (AMXAPI *AMX_CALLBACK)(AMX* amx, cell index, cell* result, cell* params);
typedef int  (AMXAPI *AMX_DEBUG)(AMX* amx);

typedef struct tagAMX_NATIVE_INFO {
    const char*  name;
    AMX_NATIVE   func;
} AMX_NATIVE_INFO;

#define AMX_USERNUM  4
#define AMX_MAGIC    0xF1E0

typedef struct tagAMX_FUNCSTUB {
    uint32_t address;
    char     name[64];
} AMX_FUNCSTUB;

typedef struct tagAMXHDR {
    int32_t  size;
    uint16_t magic;
    char     file_version;
    char     amx_version;
    int16_t  flags;
    int16_t  defsize;
    int32_t  cod;
    int32_t  dat;
    int32_t  hea;
    int32_t  stp;
    int32_t  cip;
    int32_t  publics;
    int32_t  natives;
    int32_t  libraries;
    int32_t  pubvars;
    int32_t  tags;
    int32_t  nametable;
} AMX_HEADER;

typedef struct tagAMX {
    unsigned char* base;
    unsigned char* data;
    AMX_CALLBACK   callback;
    AMX_DEBUG      debug;
    cell           cip;
    cell           frm;
    cell           hea;
    cell           hlw;
    cell           stk;
    cell           stp;
    int            flags;
    long           usertags[AMX_USERNUM];
    void*          userdata[AMX_USERNUM];
    int            error;
    int            paramcount;
    cell           pri;
    cell           alt;
    cell           reset_stk;
    cell           reset_hea;
    cell           sysreq_d;
    int            ovl_index;
    long           codesize;
} AMX;

/* AMX API ------------------------------------------------------------------ */
int  AMXAPI amx_Align16(uint16_t* v);
int  AMXAPI amx_Align32(uint32_t* v);
int  AMXAPI amx_Allot(AMX* amx, int cells, cell* amx_addr, cell** phys_addr);
int  AMXAPI amx_Callback(AMX* amx, cell index, cell* result, const cell* params);
int  AMXAPI amx_Cleanup(AMX* amx);
int  AMXAPI amx_Clone(AMX* amxClone, const AMX* amxSource, void* data);
int  AMXAPI amx_Exec(AMX* amx, cell* retval, int index);
int  AMXAPI amx_FindNative(AMX* amx, const char* name, int* index);
int  AMXAPI amx_FindPublic(AMX* amx, const char* funcname, int* index);
int  AMXAPI amx_FindPubVar(AMX* amx, const char* varname, cell* amx_addr);
int  AMXAPI amx_FindTagId(AMX* amx, cell tag_id, char* tagname);
int  AMXAPI amx_Flags(AMX* amx, uint16_t* flags);
int  AMXAPI amx_GetAddr(AMX* amx, cell amx_addr, cell** phys_addr);
int  AMXAPI amx_GetNative(AMX* amx, int index, char* funcname);
int  AMXAPI amx_GetPublic(AMX* amx, int index, char* funcname);
int  AMXAPI amx_GetPubVar(AMX* amx, int index, char* varname, cell* amx_addr);
int  AMXAPI amx_GetString(char* dest, const cell* source, int use_wchar, size_t size);
int  AMXAPI amx_GetTag(AMX* amx, int index, char* tagname, cell* tag_id);
int  AMXAPI amx_GetUserData(AMX* amx, long tag, void** ptr);
int  AMXAPI amx_Init(AMX* amx, void* program);
int  AMXAPI amx_InitJIT(AMX* amx, void* reloc_table, void* native_code);
int  AMXAPI amx_MemInfo(AMX* amx, long* codesize, long* datasize, long* stackheap);
int  AMXAPI amx_NameLength(AMX* amx, int* length);
int  AMXAPI amx_NativeInfo(const char* name, AMX_NATIVE func, AMX_NATIVE_INFO* info);
int  AMXAPI amx_NumNatives(AMX* amx, int* number);
int  AMXAPI amx_NumPublics(AMX* amx, int* number);
int  AMXAPI amx_NumPubVars(AMX* amx, int* number);
int  AMXAPI amx_NumTags(AMX* amx, int* number);
int  AMXAPI amx_Push(AMX* amx, cell value);
int  AMXAPI amx_PushArray(AMX* amx, cell* amx_addr, cell** phys_addr, const cell array[], int numcells);
int  AMXAPI amx_PushString(AMX* amx, cell* amx_addr, cell** phys_addr, const char* string, int pack, int use_wchar);
int  AMXAPI amx_RaiseError(AMX* amx, int error);
int  AMXAPI amx_Register(AMX* amx, const AMX_NATIVE_INFO* nativelist, int number);
int  AMXAPI amx_Release(AMX* amx, cell amx_addr);
int  AMXAPI amx_SetCallback(AMX* amx, AMX_CALLBACK callback);
int  AMXAPI amx_SetDebugHook(AMX* amx, AMX_DEBUG debug);
int  AMXAPI amx_SetString(cell* dest, const char* source, int pack, int use_wchar, size_t size);
int  AMXAPI amx_SetUserData(AMX* amx, long tag, void* ptr);
int  AMXAPI amx_StrLen(const cell* cstring, int* length);
int  AMXAPI amx_StrSize(const cell* cstr, int* length);
int  AMXAPI amx_UTF8Check(const char* string, int* length);
int  AMXAPI amx_UTF8Get(const char* string, const char** endptr, cell* value);
int  AMXAPI amx_UTF8Len(const cell* cstr, int* length);
int  AMXAPI amx_UTF8Put(char* string, char** endptr, int maxchars, cell value);

/* helpers ------------------------------------------------------------------ */
#define amx_Address(amx,addr) \
    (cell*)((amx)->data ? (amx)->data : ((unsigned char*)(amx)->base + (int)((AMX_HEADER*)(amx)->base)->dat) + (int)(addr))

static inline cell* MF_GetAmxAddr(AMX* amx, cell amx_addr)
{
    return (cell*)((amx)->data
        ? ((amx)->data + (int)(amx_addr))
        : (((unsigned char*)(amx)->base + (int)((AMX_HEADER*)(amx)->base)->dat) + (int)(amx_addr)));
}

/* Inline implementations for AMX helper functions used by component code.
 * These are provided by the runtime (open.mp server) at runtime via the
 * AMX function table, but we provide static inline versions here so the
 * component can link without an external amx.lib.
 */

static inline int amx_GetAddr_impl(AMX* amx, cell amx_addr, cell** phys_addr)
{
    unsigned char* data = amx->data ? amx->data
        : ((unsigned char*)amx->base + ((AMX_HEADER*)amx->base)->dat);
    *phys_addr = (cell*)(data + (int)amx_addr);
    return AMX_ERR_NONE;
}

static inline int amx_StrLen_impl(const cell* cstring, int* length)
{
    if (!cstring || !length) return AMX_ERR_PARAMS;
    int len = 0;
    if (((ucell)*cstring) > UINT_MAX >> 24) {
        // packed string
        const uint8_t* ptr = (const uint8_t*)cstring;
        while (*ptr) { ++ptr; ++len; }
    } else {
        // unpacked
        while (*cstring++) ++len;
    }
    *length = len;
    return AMX_ERR_NONE;
}

static inline int amx_GetString_impl(char* dest, const cell* source, int use_wchar, size_t size)
{
    (void)use_wchar;
    if (!dest || !source || size == 0) return AMX_ERR_PARAMS;
    size_t i = 0;
    while (i < size - 1 && source[i]) {
        dest[i] = (char)(source[i] & 0xFF);
        ++i;
    }
    dest[i] = '\0';
    return AMX_ERR_NONE;
}

#define amx_GetAddr(amx, addr, phys)   amx_GetAddr_impl((amx), (addr), (phys))
#define amx_StrLen(cstr, len)          amx_StrLen_impl((cstr), (len))
#define amx_GetString(dest, src, wc, sz) amx_GetString_impl((dest), (src), (wc), (sz))

#ifdef __cplusplus
}
#endif

#endif /* AMX_H_INCLUDED */
