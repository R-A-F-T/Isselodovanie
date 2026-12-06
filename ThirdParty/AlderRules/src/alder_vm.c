#include "alder_vm.h"
#include "quickjs.h"
#include <stdlib.h>
#include <string.h>

struct AlderVM {
    JSRuntime *runtime;
    JSContext *context;
    const char *reply;
    const char *error;
};

static void clear_strings(AlderVM *vm) {
    if (vm->reply) JS_FreeCString(vm->context, vm->reply);
    if (vm->error) JS_FreeCString(vm->context, vm->error);
    vm->reply = vm->error = NULL;
}

static void remember_exception(AlderVM *vm) {
    JSValue exception = JS_GetException(vm->context);
    vm->error = JS_ToCString(vm->context, exception);
    JS_FreeValue(vm->context, exception);
}

AlderVM *alder_open(void) {
    AlderVM *vm = calloc(1, sizeof(*vm));
    if (!vm) return NULL;
    vm->runtime = JS_NewRuntime();
    if (vm->runtime) {
        JS_SetMemoryLimit(vm->runtime, 64 * 1024 * 1024);
        JS_SetMaxStackSize(vm->runtime, 512 * 1024);
        vm->context = JS_NewContext(vm->runtime);
    }
    if (!vm->context) { alder_close(vm); return NULL; }
    return vm;
}

void alder_close(AlderVM *vm) {
    if (!vm) return;
    if (vm->context) {
        clear_strings(vm);
        JS_FreeContext(vm->context);
    }
    if (vm->runtime) JS_FreeRuntime(vm->runtime);
    free(vm);
}

int alder_load(AlderVM *vm, const char *filename, const char *source) {
    clear_strings(vm);
    JSValue result = JS_Eval(vm->context, source, strlen(source), filename, JS_EVAL_TYPE_GLOBAL);
    if (JS_IsException(result)) { remember_exception(vm); return 0; }
    JS_FreeValue(vm->context, result);
    return 1;
}

const char *alder_call(AlderVM *vm, const char *name, const char *arguments_json) {
    JSContext *ctx = vm->context;
    clear_strings(vm);
    JSValue global = JS_GetGlobalObject(ctx);
    JSValue dispatch = JS_GetPropertyStr(ctx, global, "alderDispatch");
    JSValueConst args[] = {JS_NewString(ctx, name), JS_NewString(ctx, arguments_json)};
    JSValue result = JS_Call(ctx, dispatch, JS_UNDEFINED, 2, args);
    if (JS_IsException(result)) remember_exception(vm);
    else {
        vm->reply = JS_ToCString(ctx, result);
        if (!vm->reply) remember_exception(vm);
    }
    JS_FreeValue(ctx, result);
    JS_FreeValue(ctx, args[0]);
    JS_FreeValue(ctx, args[1]);
    JS_FreeValue(ctx, dispatch);
    JS_FreeValue(ctx, global);
    return vm->reply;
}

const char *alder_error(const AlderVM *vm) {
    return vm && vm->error ? vm->error : "Game rules unavailable";
}
