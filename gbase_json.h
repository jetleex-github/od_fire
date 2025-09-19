#ifndef __EAOSOFT_JETLEEX_JSON_PARSER_20230517_142478_HXX__
#define __EAOSOFT_JETLEEX_JSON_PARSER_20230517_142478_HXX__

#include <stdint.h>

typedef int32_t int32;
typedef uint32_t uint32;
typedef int64_t int64;
typedef uint64_t uint64;


#ifdef __cplusplus
extern "C"
{
#endif

/* GJson Types: */
#define GJson_False 0
#define GJson_True 1
#define GJson_NULL 2
#define GJson_Int 3
#define GJson_Double 4
#define GJson_String 5
#define GJson_Array 6
#define GJson_Object 7

#define GJson_IsReference 256

/* The GJson structure: */
typedef struct GJson
{
    struct GJson *next, *prev; /* next/prev allow you to walk array/object chains. Alternatively, use GetArraySize/GetArrayItem/GetObjectItem */
    struct GJson *child; /* An array or object item will have a child pointer pointing to a chain of the items in the array/object. */

    int type; /* The type of the item, as above. */

    char *valuestring; /* The item's string, if type==GJson_String */
    int64 valueint; /* The item's number, if type==GJson_Number */
    double valuedouble; /* The item's number, if type==GJson_Number */
    int sign;   /* sign of valueint, 1(unsigned), -1(signed) */

    char *string; /* The item's name string, if this item is the child of, or is in the list of subitems of an object. */
} GJson;

typedef struct GJson_Hooks
{
    void *(*malloc_fn)(size_t sz);
    void (*free_fn)(void *ptr);
} GJson_Hooks;

/* Supply malloc, realloc and free functions to GJson */
extern void GJson_InitHooks(GJson_Hooks* hooks);

/* Supply a block of JSON, and this returns a GJson object you can interrogate. Call GJson_Delete when finished. */
extern GJson *GJson_Parse(const char *value, const char **ep);
/* Render a GJson entity to text for transfer/storage. Free the char* when finished. */
extern char *GJson_Print(GJson *item);
/* Render a GJson entity to text for transfer/storage without any formatting. Free the char* when finished. */
extern char *GJson_PrintUnformatted(GJson *item);
/* Delete a GJson entity and all subentities. */
extern void GJson_Delete(GJson *c);

/* Returns the number of items in an array (or object). */
extern int GJson_GetArraySize(GJson *array);
/* Retrieve item number "item" from array "array". Returns NULL if unsuccessful. */
extern GJson *GJson_GetArrayItem(GJson *array, int item);
/* Get item "string" from object. Case insensitive. */
extern GJson *GJson_GetObjectItem(GJson *object, const char *string);

/* remove gloal variable for thread safe. --by Bwar on 2020-11-15 */
/* For analysing failed parses. This returns a pointer to the parse error. You'll probably need to look a few chars back to make sense of it. Defined when GJson_Parse() returns 0. 0 when GJson_Parse() succeeds. */
/* extern const char *GJson_GetErrorPtr(); */

/* These calls create a GJson item of the appropriate type. */
extern GJson *GJson_CreateNull();
extern GJson *GJson_CreateTrue();
extern GJson *GJson_CreateFalse();
extern GJson *GJson_CreateBool(int b);
extern GJson *GJson_CreateDouble(double num, int sign);
extern GJson *GJson_CreateInt(uint64 num, int sign);
extern GJson *GJson_CreateString(const char *string);
extern GJson *GJson_CreateArray();
extern GJson *GJson_CreateObject();

/* These utilities create an Array of count items. */
extern GJson *GJson_CreateIntArray(int *numbers, int sign, int count);
extern GJson *GJson_CreateFloatArray(float *numbers, int count);
extern GJson *GJson_CreateDoubleArray(double *numbers, int count);
extern GJson *GJson_CreateStringArray(const char **strings, int count);

/* Append item to the specified array/object. */
extern void GJson_AddItemToArray(GJson *array, GJson *item);
extern void GJson_AddItemToArrayHead(GJson *array, GJson *item);    /* add by Bwar on 2015-01-28 */
extern void GJson_AddItemToObject(GJson *object, const char *string,
                GJson *item);
/* Append reference to item to the specified array/object. Use this when you want to add an existing GJson to a new GJson, but don't want to corrupt your existing GJson. */
extern void GJson_AddItemReferenceToArray(GJson *array, GJson *item);
extern void GJson_AddItemReferenceToObject(GJson *object, const char *string,
                GJson *item);

/* Remove/Detatch items from Arrays/Objects. */
extern GJson *GJson_DetachItemFromArray(GJson *array, int which);
extern void GJson_DeleteItemFromArray(GJson *array, int which);
extern GJson *GJson_DetachItemFromObject(GJson *object, const char *string);
extern void GJson_DeleteItemFromObject(GJson *object, const char *string);

/* Update array items. */
extern void GJson_ReplaceItemInArray(GJson *array, int which, GJson *newitem);
extern void GJson_ReplaceItemInObject(GJson *object, const char *string, GJson *newitem);

#define GJson_AddNullToObject(object,name)	GJson_AddItemToObject(object, name, GJson_CreateNull())
#define GJson_AddTrueToObject(object,name)	GJson_AddItemToObject(object, name, GJson_CreateTrue())
#define GJson_AddFalseToObject(object,name)		GJson_AddItemToObject(object, name, GJson_CreateFalse())
#define GJson_AddNumberToObject(object,name,n)	GJson_AddItemToObject(object, name, GJson_CreateNumber(n))
#define GJson_AddStringToObject(object,name,s)	GJson_AddItemToObject(object, name, GJson_CreateString(s))


#ifdef __cplusplus
}
#endif

#endif//__EAOSOFT_JETLEEX_JSON_PARSER_20230517_142478_HXX__
