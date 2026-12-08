#ifndef DCC_INFO_SCHEMA_H
#define DCC_INFO_SCHEMA_H

#include "dcc_qnx.h"

/* Core Foundation types of the stock AirPlay plug-in (opaque here). */
typedef const void *CFTypeRef;
typedef const void *CFStringRef;
typedef const void *CFDictionaryRef;
typedef void *CFMutableDictionaryRef;
typedef const void *CFArrayRef;
typedef void *CFMutableArrayRef;
typedef long CFIndex;
typedef int32_t OSStatus;
typedef unsigned char Boolean;

/* The CF functions the schema code needs, resolved by the caller (airplay_hook.c) or faked by the host test. */
typedef struct {
    CFStringRef (*string)(void *, const char *, uint32_t);
    void (*release)(CFTypeRef);
    CFTypeRef (*dict_get)(CFDictionaryRef, CFTypeRef);
    void (*dict_set)(CFMutableDictionaryRef, CFTypeRef, CFTypeRef);
    void (*dict_set_i64)(CFMutableDictionaryRef, CFTypeRef, int64_t);
    CFIndex (*dict_count)(CFDictionaryRef);
    void (*dict_pairs)(CFDictionaryRef, const void **, const void **);
    CFMutableDictionaryRef (*dict_new)(void *, CFIndex, const void *, const void *);
    CFIndex (*array_count)(CFArrayRef);
    CFTypeRef (*array_get)(CFArrayRef, CFIndex);
    void (*array_append)(CFMutableArrayRef, CFTypeRef);
    CFMutableArrayRef (*array_new)(void *, CFIndex, const void *);
    const void *dict_key_callbacks;
    const void *dict_value_callbacks;
    const void *array_callbacks;
    const CFTypeRef *true_value;      /* optional: address of kCFLBooleanTrue; NULL = leave the flag out */
    /* beta.17, schema C only: */
    void (*dict_remove)(CFMutableDictionaryRef, CFTypeRef);
    CFMutableArrayRef (*array_copy)(void *, CFIndex, CFArrayRef);
    const CFTypeRef *false_value;     /* optional: address of kCFLBooleanFalse; NULL = leave the two view-area flags out */
} DccCfApi;

typedef struct {
    const char *uuid;                 /* identity of the cluster display */
    const char *name;
    const char *url;                  /* initialURL */
    int width, height, width_mm, height_mm, max_fps;
    int safe_x, safe_y, safe_w, safe_h;
    const char *const *urls;          /* schema C: altScreenSuggestUIURLs */
    int url_count;
} DccClusterDisplay;

/* "Schema B": describe the cluster display the way perkthefox/mst2-cluster-nav does for the same plug-in (SDK 210.81), which was
 * tried in a car on a TechniSat unit:
 *  - /info gets extendedFeatures = [altScreen, viewAreas] (not enabledFeatures);
 *  - displays AND displayPanels = [main display, cluster display]; the main display keeps all its stock keys and gains uid (= its
 *    uuid) and initialVideoStreams;
 *  - the cluster display has uuid, uid, name, properties, size, physical size, maxFPS, features 0, initialVideoStreams, viewAreas
 *    (with safeArea and, when available, drawUIOutsideSafeArea), initialViewArea and initialURL, and NO type key.
 * Returns 1 when /info was changed. Nothing is changed (0) unless the stock list holds exactly one display with a uuid. */
int dcc_info_schema_b(const DccCfApi *cf, CFMutableDictionaryRef info, const DccClusterDisplay *cluster);

/* "Schema C" (beta.17): the /info of 1mikew/mst2-altscreen-carplay, which a MIB2 STD radio of this family answers to an iPhone with iOS 27.2
 * (that project's vehicle test; this one has no car test of it yet). Schemas A and B come from projects for older iOS; an iOS that builds its
 * cluster candidates from the receiver's own list (altScreenSuggestUIURLs) can not pick a display that has none.
 *  - works on a COPY of the stock /info (the stock dictionary stays as it is) and returns it, retained: the caller releases `base` and uses
 *    the result instead. NULL = nothing was changed (a bad argument, no memory, a missing CF function);
 *  - the root key enabledFeatures is REPLACED by [altScreen, viewAreas];
 *  - when the stock /info has a display, displays = the stock displays + one more: a clone of the FIRST stock display without
 *    primaryInputDevice, edid, platformLayer, avcc, xOffset, yOffset, windowWidth, windowHeight, with type 111, maxFPS, features 0, size,
 *    physical size, uuid, initialURL, altScreenSuggestUIURLs (cluster->urls), viewAreas [{size, origin 0/0, safeArea, and - when
 *    kCFLBooleanFalse is known - drawUIOutsideSafeArea = false and viewAreaTransitionControl = false as real booleans}] and initialViewArea 0.
 * *display_added (may be NULL) = 1 when the display was added, 0 when only the root feature list was set (the stock /info had no display). */
#define DCC_INFO_ALT_TYPE 111
CFMutableDictionaryRef dcc_info_schema_c(const DccCfApi *cf, CFDictionaryRef base, const DccClusterDisplay *cluster, int *display_added);

#endif
