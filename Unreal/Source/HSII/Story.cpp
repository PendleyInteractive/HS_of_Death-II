#include "Story.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

bool FStoryPlayer::Load(){
 if(Scenes)return true;
 const FString Dir=FPaths::ProjectContentDir()/TEXT("Story");
 FString Json;
 Placeholder=!FFileHelper::LoadFileToString(Json,*(Dir/TEXT("story.json")));
 if(Placeholder&&!FFileHelper::LoadFileToString(Json,*(Dir/TEXT("story.example.json")))){
  UE_LOG(LogTemp,Warning,TEXT("Story: no story.json or story.example.json in %s"),*Dir);return false;
 }
 TSharedPtr<FJsonObject> Root;
 if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Root)||!Root){UE_LOG(LogTemp,Error,TEXT("Story: unreadable JSON"));return false;}
 const TSharedPtr<FJsonObject>* Found=nullptr;
 if(!Root->TryGetObjectField(TEXT("scenes"),Found))return false;
 Scenes=*Found;
 UE_LOG(LogTemp,Display,TEXT("Story: loaded %d scenes%s"),Scenes->Values.Num(),Placeholder?TEXT(" (placeholder)"):TEXT(""));
 return true;
}

bool FStoryPlayer::Has(const FString& Name) const{ return Scenes&&Scenes->HasTypedField<EJson::Array>(Name); }

bool FStoryPlayer::Start(const FString& Name){
 if(!Load()||!Has(Name))return false;
 Stack.Reset();Options.Reset();OptionOps.Reset();Next.Empty();Lines=0;
 Scene=Name;Stack.Add({Scenes->GetArrayField(Name),0});
 return Step();
}

bool FStoryPlayer::Step(){
 Options.Reset();OptionOps.Reset();
 while(Stack.Num()){
  FFrame& Top=Stack.Last();
  if(Top.Index>=Top.Ops.Num()){Stack.Pop();continue;}
  const TSharedPtr<FJsonObject> Op=Top.Ops[Top.Index++]->AsObject();
  if(!Op)continue;
  const FString T=Op->GetStringField(TEXT("t"));
  if(T==TEXT("say")||T==TEXT("center")){
   Center=T==TEXT("center");
   Who=Center?FString():Op->GetStringField(TEXT("who"));
   Text=Op->GetStringField(TEXT("text"));
   ++Lines;return true;
  }
  if(T==TEXT("sound")){Sounds.Add(Op->GetStringField(TEXT("name")));continue;}
  if(T==TEXT("music")){Music.Add(Op->GetStringField(TEXT("name")));continue;}
  if(T==TEXT("stop")){if(Op->GetStringField(TEXT("channel"))==TEXT("music"))StopMusic=true;continue;}
  if(T==TEXT("menu")){
   for(const auto& V:Op->GetArrayField(TEXT("options"))){
    const auto O=V->AsObject();
    Options.Add(O->GetStringField(TEXT("text")));
    OptionOps.Add(O->GetArrayField(TEXT("ops")));
   }
   if(Options.Num())return true;
   continue;
  }
  if(T==TEXT("jump")){Next=Op->GetStringField(TEXT("to"));Stack.Reset();return false;}
  if(T==TEXT("return")){Stack.Reset();return false;}
 }
 return false;
}

bool FStoryPlayer::Pick(int32 Index){
 if(!OptionOps.IsValidIndex(Index))return Step();
 auto Ops=OptionOps[Index];
 Options.Reset();OptionOps.Reset();
 Stack.Add({MoveTemp(Ops),0});
 return Step();
}
