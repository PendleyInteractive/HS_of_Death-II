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

FString FStoryPlayer::Fill(const FString& In) const{
 if(const FString* Whole=Vars.Find(In))return *Whole;
 FString Out=In;
 for(const auto& V:Vars)Out.ReplaceInline(*(TEXT("[")+V.Key+TEXT("]")),*V.Value,ESearchCase::CaseSensitive);
 return Out;
}

namespace {
// A small recursive-descent reader for the conditions the scripts use.
struct FCond {
 const TMap<FString,FString>& Vars; TArray<FString> T; int32 P=0;
 FCond(const TMap<FString,FString>& InVars,const FString& S):Vars(InVars){
  for(int32 i=0;i<S.Len();){
   const TCHAR c=S[i];
   if(FChar::IsWhitespace(c)){++i;continue;}
   if(c=='"'||c=='\''){int32 j=i+1;while(j<S.Len()&&S[j]!=c)++j;T.Add(S.Mid(i,j-i+1));i=j+1;continue;}
   if(c=='('||c==')'||c=='['||c==']'||c==','){T.Add(FString::Chr(c));++i;continue;}
   if(c=='='||c=='!'||c=='<'||c=='>'){const bool Two=i+1<S.Len()&&S[i+1]=='=';T.Add(S.Mid(i,Two?2:1));i+=Two?2:1;continue;}
   int32 j=i;while(j<S.Len()&&(FChar::IsAlnum(S[j])||S[j]=='_'||S[j]=='.'||S[j]=='-'))++j;
   if(j==i)j=i+1;
   T.Add(S.Mid(i,j-i));i=j;
  }
 }
 const FString& Peek() const{static const FString None;return T.IsValidIndex(P)?T[P]:None;}
 bool Accept(const TCHAR* W){if(Peek()==W){++P;return true;}return false;}
 FString Value(){ // a literal or a variable's value
  const FString Tok=Peek();++P;
  if(Tok.StartsWith(TEXT("\""))||Tok.StartsWith(TEXT("'")))return Tok.Mid(1,Tok.Len()-2);
  if(Tok==TEXT("True"))return TEXT("True");
  if(Tok==TEXT("False")||Tok==TEXT("None"))return FString();
  if(Tok.Len()&&(FChar::IsDigit(Tok[0])||Tok[0]=='-'))return Tok;
  const FString* V=Vars.Find(Tok);return V?*V:FString();
 }
 static bool Truthy(const FString& V){return !V.IsEmpty()&&V!=TEXT("False")&&V!=TEXT("0")&&V!=TEXT("||");}
 bool Compare(){
  if(Accept(TEXT("not")))return !Compare();
  if(Accept(TEXT("("))){const bool R=Or();Accept(TEXT(")"));return R;}
  const FString L=Value();
  const FString Op=Peek();
  if(Op==TEXT("in")||(Op==TEXT("not")&&T.IsValidIndex(P+1)&&T[P+1]==TEXT("in"))){
   const bool Negate=Op==TEXT("not");P+=Negate?2:1;bool Found=false;
   if(Accept(TEXT("("))||Accept(TEXT("["))){
    while(P<T.Num()&&Peek()!=TEXT(")")&&Peek()!=TEXT("]")){if(Peek()==TEXT(",")){++P;continue;}Found|=Value()==L;}
    ++P;
   }else Found=Value().Contains(TEXT("|")+L+TEXT("|"));
   return Found!=Negate;
  }
  if(Op==TEXT("==")||Op==TEXT("!=")||Op==TEXT("<")||Op==TEXT(">")||Op==TEXT("<=")||Op==TEXT(">=")){
   ++P;const FString R=Value();
   if(Op==TEXT("=="))return L==R;
   if(Op==TEXT("!="))return L!=R;
   const double A=FCString::Atod(*L),B=FCString::Atod(*R);
   return Op==TEXT("<")?A<B:Op==TEXT(">")?A>B:Op==TEXT("<=")?A<=B:A>=B;
  }
  return Truthy(L);
 }
 bool And(){bool R=Compare();while(Accept(TEXT("and"))){const bool N=Compare();R=R&&N;}return R;}
 bool Or(){bool R=And();while(Accept(TEXT("or"))){const bool N=And();R=R||N;}return R;}
};
}

bool FStoryPlayer::Test(const FString& Condition) const{
 if(Condition.TrimStartAndEnd().IsEmpty())return true;
 FCond C(Vars,Condition);return C.Or();
}

bool FStoryPlayer::Has(const FString& Name) const{ return Scenes&&Scenes->HasTypedField<EJson::Array>(Name); }

bool FStoryPlayer::Start(const FString& Name){
 if(!Load()||!Has(Name))return false;
 Stack.Reset();Options.Reset();OptionOps.Reset();Next.Empty();Lines=0;
 RootScene=Name;
 return Enter(Name);
}

// Opens a label and runs to its first line. Start() clears the scene; Enter() also serves its branches.
bool FStoryPlayer::Enter(const FString& Name){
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
   Who=Center?FString():Fill(Op->GetStringField(TEXT("who")));
   Text=Fill(Op->GetStringField(TEXT("text")));
   ++Lines;return true;
  }
  if(T==TEXT("sound")){Sounds.Add(Op->GetStringField(TEXT("name")));continue;}
  if(T==TEXT("music")){Music.Add(Op->GetStringField(TEXT("name")));continue;}
  if(T==TEXT("stop")){if(Op->GetStringField(TEXT("channel"))==TEXT("music"))StopMusic=true;continue;}
  if(T==TEXT("menu")){
   for(const auto& V:Op->GetArrayField(TEXT("options"))){
    const auto O=V->AsObject();
    FString Cond;if(O->TryGetStringField(TEXT("if"),Cond)&&!Test(Cond))continue;
    Options.Add(Fill(O->GetStringField(TEXT("text"))));
    OptionOps.Add(O->GetArrayField(TEXT("ops")));
   }
   if(Options.Num())return true;
   continue;
  }
  if(T==TEXT("if")){
   for(const auto& V:Op->GetArrayField(TEXT("branches"))){
    const auto B=V->AsObject();
    if(B&&Test(B->GetStringField(TEXT("if")))){Stack.Add({B->GetArrayField(TEXT("ops")),0});break;}
   }
   continue;
  }
  if(T==TEXT("set")){Vars.Add(Op->GetStringField(TEXT("name")),Op->GetStringField(TEXT("value")));continue;}
  if(T==TEXT("collect")){
   FString& E=Vars.FindOrAdd(TEXT("evidence"));if(E.IsEmpty())E=TEXT("|");
   const FString Key=Op->GetStringField(TEXT("name"))+TEXT("|");if(!E.Contains(TEXT("|")+Key))E+=Key;
   continue;
  }
  if(T==TEXT("jump")){
   const FString To=Op->GetStringField(TEXT("to"));Next=To;Stack.Reset();
   // A branch of this scene (its label with a __ part) plays on. A jump to another scene ends the station.
   if(To.StartsWith(RootScene+TEXT("__"))&&Has(To))return Enter(To);
   return false;
  }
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
