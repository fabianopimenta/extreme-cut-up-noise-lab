# Release-only rules. The debug APK is the current delivery target.
-keepclasseswithmembernames class * {
    native <methods>;
}
