#include <jni.h>
#include <android/log.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <dlfcn.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <dirent.h>
#include <link.h>
#include <sys/uio.h>
#include <elf.h>
#include <errno.h>
#include <asm/ptrace.h>

#define LOG_TAG "MansoryInjector"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

#ifndef PTRACE_GETREGSET
#define PTRACE_GETREGSET 0x4204
#endif
#ifndef PTRACE_SETREGSET
#define PTRACE_SETREGSET 0x4205
#endif
#ifndef NT_PRSTATUS
#define NT_PRSTATUS 1
#endif

static pid_t find_pid(const char* package_name) {
    DIR* dir = opendir("/proc");
    if (!dir) return -1;

    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        if (entry->d_type != DT_DIR) continue;
        pid_t pid = atoi(entry->d_name);
        if (pid <= 0) continue;

        char cmdline_path[256];
        snprintf(cmdline_path, sizeof(cmdline_path), "/proc/%d/cmdline", pid);
        FILE* fp = fopen(cmdline_path, "r");
        if (fp) {
            char cmdline[256];
            if (fgets(cmdline, sizeof(cmdline), fp)) {
                if (strstr(cmdline, package_name)) {
                    fclose(fp);
                    closedir(dir);
                    return pid;
                }
            }
            fclose(fp);
        }
    }
    closedir(dir);
    return -1;
}

static uintptr_t get_remote_addr(pid_t pid, const char* local_lib, const char* remote_lib) {
    char maps_path[256];
    snprintf(maps_path, sizeof(maps_path), "/proc/%d/maps", pid);
    FILE* fp = fopen(maps_path, "r");
    if (!fp) return 0;

    char line[512];
    uintptr_t local_base = 0, remote_base = 0;
    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, local_lib)) {
            sscanf(line, "%lx", &local_base);
            break;
        }
    }
    fclose(fp);

    fp = fopen(maps_path, "r");
    if (!fp) return 0;
    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, remote_lib)) {
            sscanf(line, "%lx", &remote_base);
            break;
        }
    }
    fclose(fp);

    if (!local_base || !remote_base) return 0;

    void* local_handle = dlopen(local_lib, RTLD_NOW);
    if (!local_handle) return 0;
    uintptr_t local_sym = (uintptr_t)dlsym(local_handle, "JNI_OnLoad");
    dlclose(local_handle);

    if (!local_sym) return 0;
    return remote_base + (local_sym - local_base);
}

static int ptrace_call(pid_t pid, uintptr_t addr, long* params, int num_params, struct user_pt_regs* regs) {
    memset(regs, 0, sizeof(struct user_pt_regs));
    for (int i = 0; i < num_params && i < 8; i++) {
        regs->regs[i] = params[i];
    }
    regs->pc = addr;

    struct iovec iov = { regs, sizeof(struct user_pt_regs) };
    if (ptrace(PTRACE_SETREGSET, pid, (void*)NT_PRSTATUS, &iov) < 0) {
        LOGE("PTRACE_SETREGSET failed: %s", strerror(errno));
        return -1;
    }

    if (ptrace(PTRACE_CONT, pid, nullptr, nullptr) < 0) {
        LOGE("PTRACE_CONT failed: %s", strerror(errno));
        return -1;
    }

    int status;
    waitpid(pid, &status, WUNTRACED);
    if (WIFSTOPPED(status) && WSTOPSIG(status) == SIGTRAP) {
        ptrace(PTRACE_GETREGSET, pid, (void*)NT_PRSTATUS, &iov);
        return 0;
    }
    return -1;
}

static int ptrace_call_wrapper(pid_t pid, const char* func_name, const char* lib_path, long* params, int num_params) {
    struct user_pt_regs regs, original_regs;
    struct iovec iov = { &original_regs, sizeof(struct user_pt_regs) };
    ptrace(PTRACE_GETREGSET, pid, (void*)NT_PRSTATUS, &iov);

    uintptr_t dlopen_addr = get_remote_addr(pid, "/system/lib64/libdl.so", "libdl.so");
    if (!dlopen_addr) {
        LOGE("Failed to find dlopen in target");
        return -1;
    }

    void* local_handle = dlopen(lib_path, RTLD_NOW);
    if (!local_handle) {
        LOGE("dlopen local failed: %s", dlerror());
        return -1;
    }
    uintptr_t local_dlopen = (uintptr_t)dlsym(local_handle, "dlopen");
    dlclose(local_handle);

    if (!local_dlopen) {
        LOGE("dlsym dlopen failed");
        return -1;
    }

    LOGI("dlopen at %lx, calling with %s", dlopen_addr, lib_path);

    params[0] = (long)lib_path;
    params[1] = RTLD_NOW;

    int ret = ptrace_call(pid, dlopen_addr, params, 2, &regs);
    
    iov.iov_base = &original_regs;
    ptrace(PTRACE_SETREGSET, pid, (void*)NT_PRSTATUS, &iov);
    return ret;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_br_reev3_InjectorService_injectLibrary(JNIEnv* env, jclass clazz, jstring jlibpath, jstring jpackage) {
    const char* lib_path = env->GetStringUTFChars(jlibpath, nullptr);
    const char* package = env->GetStringUTFChars(jpackage, nullptr);

    LOGI("Starting injection: lib=%s, target=%s", lib_path, package);

    pid_t pid = find_pid(package);
    if (pid <= 0) {
        LOGE("Target process not found: %s", package);
        env->ReleaseStringUTFChars(jlibpath, lib_path);
        env->ReleaseStringUTFChars(jpackage, package);
        return JNI_FALSE;
    }
    LOGI("Found target PID: %d", pid);

    if (ptrace(PTRACE_ATTACH, pid, nullptr, nullptr) < 0) {
        LOGE("PTRACE_ATTACH failed: %s", strerror(errno));
        env->ReleaseStringUTFChars(jlibpath, lib_path);
        env->ReleaseStringUTFChars(jpackage, package);
        return JNI_FALSE;
    }
    int status;
    waitpid(pid, &status, WUNTRACED);
    LOGI("Attached to PID %d", pid);

    long params[8] = {0};
    int ret = ptrace_call_wrapper(pid, "dlopen", lib_path, params, 2);

    ptrace(PTRACE_DETACH, pid, nullptr, nullptr);
    LOGI("Injection %s (ret=%d)", ret == 0 ? "success" : "failed", ret);

    env->ReleaseStringUTFChars(jlibpath, lib_path);
    env->ReleaseStringUTFChars(jpackage, package);
    return ret == 0 ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_br_reev3_InjectorService_findTargetPid(JNIEnv* env, jclass clazz, jstring jpackage) {
    const char* package = env->GetStringUTFChars(jpackage, nullptr);
    pid_t pid = find_pid(package);
    env->ReleaseStringUTFChars(jpackage, package);
    return pid > 0 ? pid : -1;
}