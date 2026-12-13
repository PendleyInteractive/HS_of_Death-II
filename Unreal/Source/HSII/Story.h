#pragma once
#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"

// Plays scenes converted from the Ren'Py scripts (Tools/rpy_to_story.py) inside the 3D game.
// Reads Content/Story/story.json (local, git-ignored), or story.example.json (placeholder) when absent.
struct FStoryPlayer {
 TSharedPtr<FJsonObject> Scenes;
 struct FFrame { TArray<TSharedPtr<FJsonValue>> Ops; int32 Index=0; };
 TArray<FFrame> Stack;
 FString Scene, Who, Text, Next;
 bool Center=false, Placeholder=false;
 int32 Lines=0;
 TArray<FString> Options;
 TArray<TArray<TSharedPtr<FJsonValue>>> OptionOps;
 TArray<FString> Sounds, Music;
 bool StopMusic=false;

 bool Load();
 bool Has(const FString& Name) const;
 bool Start(const FString& Name);
 // Runs to the next line or menu. Returns false when the scene is over.
 bool Step();
 // Chooses a menu option and runs to its first line.
 bool Pick(int32 Index);
 bool Active() const { return Stack.Num()>0||Options.Num()>0; }
};
