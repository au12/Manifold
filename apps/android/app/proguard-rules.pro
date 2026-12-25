# The native library finds these by name.
-keep class com.au12.manifold.Core { *; }

# The code is public, so hiding names gains nothing, and a crash in someone's report has to say where it was.
-dontobfuscate
-keepattributes SourceFile,LineNumberTable
