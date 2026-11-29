#pragma once
#include <Unreal/FString.hpp>
#include <Unreal/Core/Containers/FUtf8String.hpp>
#include <Unreal/NameTypes.hpp>
#include <Unreal/CoreUObject/UObject/TopLevelAssetPath.hpp>
namespace RC::Unreal
{
    // The engine layout of FSoftObjectPath varies by version:
    //   4.18 to 5.0:  FName AssetPathName;      FString SubPathString;
    //   5.1+:         FTopLevelAssetPath AssetPath (two FNames); FString SubPathString;
    //   later (5.7 at least): the same with FUtf8String SubPathString - its kind is read from reflection too.
    // Storage below covers the largest known layout. The active layout is resolved at runtime,
    // preferring live reflection (/Script/CoreUObject.SoftObjectPath) over version rules, so
    // modified engines that backported or diverged behave correctly with no compile-time
    // branching. Accessors read and write through the resolved layout.
    struct RC_UE_API FSoftObjectPath
    {
        struct Layout
        {
            int32 TotalSize{};
            int32 SubPathOffset{};
            int32 NameSize{};
            bool bUsesTopLevelAssetPath{};
            bool bUtf8SubPath{};
            bool bResolvedFromReflection{};
        };

        static constexpr int32 MaxStorageSize = 0x28;

        // Resolved once on first use; TypeChecker triggers resolution during init so the
        // reflection-based path wins in practice
        static auto GetLayout() -> const Layout&;

        // Size of the engine's FSoftObjectPath; usable for container striding
        static auto StaticSize() -> int32;

      private:
        alignas(8) uint8 Storage[MaxStorageSize]{};

        // The sub path as the engine keeps it: an FString, or an FUtf8String (Layout::bUtf8SubPath); the other one is null.
        auto SubPathWide() -> FString*;
        auto SubPathWide() const -> const FString*;
        auto SubPathUtf8() -> FUtf8String*;
        auto SubPathUtf8() const -> const FUtf8String*;
        auto SubPathEmpty() const -> bool;
        auto SetSubPath(const FString& Value) -> void;
        auto CopySubPath(const FSoftObjectPath& Other) -> void;
        auto DestroySubPath() -> void;
        auto ReadNameAt(int32 ByteOffset) const -> FName;
        auto WriteNameAt(int32 ByteOffset, const FName& Name) -> void;
        // The asset part (everything before the optional ':') as a string, layout-aware
        auto AssetPathToFString() const -> FString;

      public:
        FSoftObjectPath()
        {
        }

        /** Construct from a path string. Non-explicit for backwards compatibility. */
        FSoftObjectPath(const FString& Path)
        {
            SetPath(Path);
        }

        explicit FSoftObjectPath(TYPE_OF_NULLPTR)
        {
        }

        /** Construct from an existing object in memory */
        FSoftObjectPath(const UObject* InObject);

        FSoftObjectPath(const FSoftObjectPath& Other);
        FSoftObjectPath& operator=(const FSoftObjectPath& Other);
        FSoftObjectPath(FSoftObjectPath&& Other) noexcept;
        FSoftObjectPath& operator=(FSoftObjectPath&& Other) noexcept;
        ~FSoftObjectPath();

        FSoftObjectPath& operator=(const FString& Path)
        {
            SetPath(Path);
            return *this;
        }

        /** Returns string representation of reference, in form /package/path.assetname[:subpath] */
        FString ToString() const;

        /** Returns the entire asset path as an FName, including both package and asset but not sub object.
            On 5.1+ layouts the FName is created on demand from the stored FTopLevelAssetPath. */
        FName GetAssetPathName() const;

        /** Returns the asset path as package and asset names. Synthesized by splitting on pre-5.1 layouts. */
        FTopLevelAssetPath GetAssetPath() const;

        /** Returns string version of asset path, including both package and asset but not sub object */
        FString GetAssetPathString() const;

        /** Returns the sub path, which is often empty (a copy, converted from UTF-8 where the engine keeps it so) */
        FString GetSubPathString() const;

        /** The stored sub path itself: the one of the engine's kind is not null */
        FString* GetSubPathWide() { return SubPathWide(); }
        FUtf8String* GetSubPathUtf8() { return SubPathUtf8(); }

        /** Sets asset path of this reference based on a string path */
        void SetPath(const FString& Path);

        /**
        * Attempts to load the asset, this will call LoadObject which can be very slow
        * @return Loaded UObject, or nullptr if the reference is null or the asset fails to load
        */
        UObject* TryLoad(/*FUObjectSerializeContext* InLoadContext = nullptr*/) const;

        /**
        * Attempts to find a currently loaded object that matches this path
        *
        * @return Found UObject, or nullptr if not currently in memory
        */
        UObject* ResolveObject() const;

        /** Resets reference to point to null */
        void Reset();

        /** Check if this could possibly refer to a real object, or was initialized to null */
        bool IsValid() const
        {
            return !IsNull();
        }

        /** Checks to see if this is initialized to null */
        bool IsNull() const;

        /** Check if this represents an asset, meaning it is not null but does not have a sub path */
        bool IsAsset() const
        {
            return !IsNull() && SubPathEmpty();
        }

        /** Check if this represents a sub object, meaning it has a sub path */
        bool IsSubobject() const
        {
            return !IsNull() && !SubPathEmpty();
        }

        /** Code needed by FSoftObjectPtr internals */
        static int32 GetCurrentTag();
        static FSoftObjectPath GetOrCreateIDForObject(const UObject* Object);

      private:
        UObject* ResolveObjectInternal() const;
        UObject* ResolveObjectInternal(const TCHAR* PathString) const;
    };
}
