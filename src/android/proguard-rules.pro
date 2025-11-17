# Angband Android ProGuard Rules

# Keep native methods
-keepclasseswithmembernames class * {
    native <methods>;
}

# Keep AngbandActivity and its native methods
-keep class org.angband.AngbandActivity {
    native <methods>;
    public <methods>;
}

# Keep AngbandView
-keep class org.angband.AngbandView {
    public <methods>;
}

# Keep all classes in org.angband package
-keep class org.angband.** {
    *;
}

# Don't warn about missing platform classes
-dontwarn android.**
-dontwarn androidx.**

# Keep annotations
-keepattributes *Annotation*

# Keep source file and line numbers for better crash reports
-keepattributes SourceFile,LineNumberTable

# Preserve the special static methods that are required in all enumeration classes
-keepclassmembers enum * {
    public static **[] values();
    public static ** valueOf(java.lang.String);
}

# Remove logging in release builds
-assumenosideeffects class android.util.Log {
    public static *** d(...);
    public static *** v(...);
    public static *** i(...);
}
