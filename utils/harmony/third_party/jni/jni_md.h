/*
 * jni_md.h — OpenHarmony / musl (aarch64) 版本的 JNI 机器相关定义。
 *
 * 原始 jni.h 里 #include "jni_md.h"，各平台各写一份。鸿蒙是 aarch64 + musl，
 * 与 Linux 的约定一致：long 为 64 位，可见性用 visibility("default")。
 * jni.h 来自本地 JBR 的 include/jni.h（OpenJDK，GPLv2 + Classpath Exception）。
 */
#ifndef _JAVASOFT_JNI_MD_H_
#define _JAVASOFT_JNI_MD_H_

#ifndef JNIEXPORT
#define JNIEXPORT __attribute__((visibility("default")))
#endif
#ifndef JNIIMPORT
#define JNIIMPORT
#endif
#ifndef JNICALL
#define JNICALL
#endif

typedef int jint;
#if defined(__LP64__) || defined(_LP64)
typedef long jlong;
#else
typedef long long jlong;
#endif
typedef signed char jbyte;

#endif /* _JAVASOFT_JNI_MD_H_ */
