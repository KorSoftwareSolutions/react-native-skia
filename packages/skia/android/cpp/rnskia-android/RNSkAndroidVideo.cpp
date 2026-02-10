#include <memory>
#include <string>

#if __ANDROID_API__ >= 26
#include <android/hardware_buffer_jni.h>
#endif

#include "RNSkLog.h"

#if defined(SK_GRAPHITE)
#include "RNDawnContext.h"
#else
#include "OpenGLContext.h"
#endif

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdocumentation"

#include "include/core/SkImage.h"
#include "include/core/SkSize.h"

#pragma clang diagnostic pop

#include "RNSkAndroidVideo.h"

namespace RNSkia {

namespace jsi = facebook::jsi;
namespace jni = facebook::jni;

RNSkAndroidVideo::RNSkAndroidVideo(jni::global_ref<jobject> jniVideo)
    : _jniVideo(jniVideo) {
#if __ANDROID_API__ < 26
  throw std::runtime_error("Skia Videos are only support on API 26 and above");
#endif
}

RNSkAndroidVideo::~RNSkAndroidVideo() = default;

sk_sp<SkImage> RNSkAndroidVideo::nextImage(double *timeStamp) {
#if __ANDROID_API__ >= 26
  JNIEnv *env = facebook::jni::Environment::current();
  // Get the Java class and method ID
  jclass cls = env->GetObjectClass(_jniVideo.get());
  jmethodID mid =
      env->GetMethodID(cls, "nextImage", "()Landroid/hardware/HardwareBuffer;");
  if (mid == nullptr) {
    // Method not found, handle error
    RNSkLogger::logToConsole("nextImage method not found");
    env->DeleteLocalRef(cls);
    return nullptr;
  }
  // Call the Java method
  jobject jHardwareBuffer = env->CallObjectMethod(_jniVideo.get(), mid);
  env->DeleteLocalRef(cls);
  if (jHardwareBuffer == nullptr) {
    RNSkLogger::logToConsole("Buffer not found");
    // Null return, handle error
    return nullptr;
  }
  // Convert jobject to AHardwareBuffer
  AHardwareBuffer *buffer =
      AHardwareBuffer_fromHardwareBuffer(env, jHardwareBuffer);
  env->DeleteLocalRef(jHardwareBuffer);
#if defined(SK_GRAPHITE)
  return DawnContext::getInstance().MakeImageFromBuffer(buffer);
#else
  return OpenGLContext::getInstance().MakeImageFromBuffer(buffer);
#endif
#else
  return nullptr;
#endif
}

double RNSkAndroidVideo::duration() {
  JNIEnv *env = facebook::jni::Environment::current();
  jclass cls = env->GetObjectClass(_jniVideo.get());
  jmethodID mid = env->GetMethodID(cls, "getDuration", "()D");
  if (!mid) {
    RNSkLogger::logToConsole("getDuration method not found");
    env->DeleteLocalRef(cls);
    return 0.0;
  }
  double result = env->CallDoubleMethod(_jniVideo.get(), mid);
  env->DeleteLocalRef(cls);
  return result;
}

double RNSkAndroidVideo::framerate() {
  JNIEnv *env = facebook::jni::Environment::current();
  jclass cls = env->GetObjectClass(_jniVideo.get());
  jmethodID mid = env->GetMethodID(cls, "getFrameRate", "()D");
  if (!mid) {
    RNSkLogger::logToConsole("getFrameRate method not found");
    env->DeleteLocalRef(cls);
    return 0.0;
  }
  double result = env->CallDoubleMethod(_jniVideo.get(), mid);
  env->DeleteLocalRef(cls);
  return result;
}

void RNSkAndroidVideo::seek(double timestamp) {
  JNIEnv *env = facebook::jni::Environment::current();
  jclass cls = env->GetObjectClass(_jniVideo.get());
  jmethodID mid = env->GetMethodID(cls, "seek", "(D)V");
  if (!mid) {
    RNSkLogger::logToConsole("seek method not found");
    env->DeleteLocalRef(cls);
    return;
  }
  env->CallVoidMethod(_jniVideo.get(), mid, static_cast<jdouble>(timestamp));
  env->DeleteLocalRef(cls);
}

float RNSkAndroidVideo::getRotationInDegrees() {
  JNIEnv *env = facebook::jni::Environment::current();
  jclass cls = env->GetObjectClass(_jniVideo.get());
  jmethodID mid = env->GetMethodID(cls, "getRotationDegrees", "()I");
  if (!mid) {
    RNSkLogger::logToConsole("getRotationDegrees method not found");
    env->DeleteLocalRef(cls);
    return 0;
  }
  auto rotation = env->CallIntMethod(_jniVideo.get(), mid);
  env->DeleteLocalRef(cls);
  return static_cast<float>(rotation);
}

SkISize RNSkAndroidVideo::getSize() {
  JNIEnv *env = facebook::jni::Environment::current();
  jclass cls = env->GetObjectClass(_jniVideo.get());
  jmethodID mid =
      env->GetMethodID(cls, "getSize", "()Landroid/graphics/Point;");
  if (!mid) {
    RNSkLogger::logToConsole("getSize method not found");
    env->DeleteLocalRef(cls);
    return SkISize::Make(0, 0);
  }
  jobject jPoint = env->CallObjectMethod(_jniVideo.get(), mid);
  env->DeleteLocalRef(cls);
  jclass pointCls = env->GetObjectClass(jPoint);

  jfieldID xFid = env->GetFieldID(pointCls, "x", "I");
  jfieldID yFid = env->GetFieldID(pointCls, "y", "I");
  if (!xFid || !yFid) {
    RNSkLogger::logToConsole("Point class fields not found");
    env->DeleteLocalRef(pointCls);
    env->DeleteLocalRef(jPoint);
    return SkISize::Make(0, 0);
  }

  jint width = env->GetIntField(jPoint, xFid);
  jint height = env->GetIntField(jPoint, yFid);

  env->DeleteLocalRef(pointCls);
  env->DeleteLocalRef(jPoint);
  return SkISize::Make(width, height);
}

void RNSkAndroidVideo::play() {
  JNIEnv *env = facebook::jni::Environment::current();
  jclass cls = env->GetObjectClass(_jniVideo.get());
  jmethodID mid = env->GetMethodID(cls, "play", "()V");
  if (!mid) {
    RNSkLogger::logToConsole("play method not found");
    env->DeleteLocalRef(cls);
    return;
  }
  env->CallVoidMethod(_jniVideo.get(), mid);
  env->DeleteLocalRef(cls);
}

void RNSkAndroidVideo::pause() {
  JNIEnv *env = facebook::jni::Environment::current();
  jclass cls = env->GetObjectClass(_jniVideo.get());
  jmethodID mid = env->GetMethodID(cls, "pause", "()V");
  if (!mid) {
    RNSkLogger::logToConsole("pause method not found");
    env->DeleteLocalRef(cls);
    return;
  }
  env->CallVoidMethod(_jniVideo.get(), mid);
  env->DeleteLocalRef(cls);
}

void RNSkAndroidVideo::setVolume(float volume) {
  JNIEnv *env = facebook::jni::Environment::current();
  jclass cls = env->GetObjectClass(_jniVideo.get());
  jmethodID mid = env->GetMethodID(cls, "setVolume", "(F)V");
  if (!mid) {
    RNSkLogger::logToConsole("setVolume method not found");
    env->DeleteLocalRef(cls);
    return;
  }
  env->CallVoidMethod(_jniVideo.get(), mid, volume);
  env->DeleteLocalRef(cls);
}

double RNSkAndroidVideo::currentTime() {
  JNIEnv *env = facebook::jni::Environment::current();
  jclass cls = env->GetObjectClass(_jniVideo.get());
  jmethodID mid = env->GetMethodID(cls, "getCurrentTime", "()D");
  if (!mid) {
    RNSkLogger::logToConsole("getCurrentTime method not found");
    env->DeleteLocalRef(cls);
    return 0.0;
  }
  double result = env->CallDoubleMethod(_jniVideo.get(), mid);
  env->DeleteLocalRef(cls);
  return result;
}

void RNSkAndroidVideo::setLooping(bool looping) {
  JNIEnv *env = facebook::jni::Environment::current();
  jclass cls = env->GetObjectClass(_jniVideo.get());
  jmethodID mid = env->GetMethodID(cls, "setLooping", "(Z)V");
  if (!mid) {
    RNSkLogger::logToConsole("setLooping method not found");
    env->DeleteLocalRef(cls);
    return;
  }
  env->CallVoidMethod(_jniVideo.get(), mid, static_cast<jboolean>(looping));
  env->DeleteLocalRef(cls);
}

bool RNSkAndroidVideo::isPlaying() {
  JNIEnv *env = facebook::jni::Environment::current();
  jclass cls = env->GetObjectClass(_jniVideo.get());
  jmethodID mid = env->GetMethodID(cls, "getIsPlaying", "()Z");
  if (!mid) {
    RNSkLogger::logToConsole("getIsPlaying method not found");
    env->DeleteLocalRef(cls);
    return false;
  }
  bool result = env->CallBooleanMethod(_jniVideo.get(), mid);
  env->DeleteLocalRef(cls);
  return result;
}

} // namespace RNSkia
