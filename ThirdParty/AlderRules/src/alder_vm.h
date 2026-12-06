#ifndef ALDER_VM_H
#define ALDER_VM_H
#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) && defined(ALDER_RULES_EXPORT)
#define ALDER_API __declspec(dllexport)
#else
#define ALDER_API
#endif

typedef struct AlderVM AlderVM;
ALDER_API AlderVM *alder_open(void);
ALDER_API void alder_close(AlderVM *vm);
ALDER_API int alder_load(AlderVM *vm, const char *filename, const char *source);
// Returned UTF-8 bytes belong to the VM until the next call or destruction.
ALDER_API const char *alder_call(AlderVM *vm, const char *name, const char *arguments_json);
ALDER_API const char *alder_error(const AlderVM *vm);

#ifdef __cplusplus
}
#endif
#endif
