{
 using M=r43::Mode; using R=courtFog::Result; using F=courtFog::Package;
 if(argc==3&&!wcscmp(argv[1],L"--editor-fixture")){
   // Isolated copies only. Do not initialize or call any game or mod entry point.
   S root=argv[2];if(root.back()!=L'\\')root+=L'\\';
   CHECK(GetFileAttributesW((root+L"fixture-only").c_str())!=INVALID_FILE_ATTRIBUTES);
   wcscpy_s(fileName,(root+L"SAN14Mods\\CourtView.log").c_str());
   auto ed=LoadLibraryExW((root+L"SAN14_ScenarioEditor.dll").c_str(),nullptr,DONT_RESOLVE_DLL_REFERENCES);
   CHECK(ed);
   auto fn=MenuUpdate(uintptr_t(ed)+courtEditor::updateRva);
   CHECK(!courtEditor::inspect(root+L"wrong\\",fn));
   CHECK(!courtEditor::inspect(root,MenuUpdate(uintptr_t(fn)+1)));
   auto ptr=courtEditor::inspect(root,fn);
   CHECK(ptr&&!*ptr);
   put<MenuUpdate>(baseImage,r43::menuRva,fn);
   auto native=MenuUpdate(baseImage+r43::gameTick);
   *ptr=native;
   r43::Choice c;
   CHECK(r43::select(c)&&c.mode==M::AfterEditor&&c.inner==native&&c.videoRoot.empty());
   CHECK(c.flags==r43::chainOK&&r43::confirmed(c,2,fn)&&!r43::confirmed(c,1,fn));
   *ptr=fn;CHECK(!c.intact()&&!r43::select(c));
   *ptr=nullptr;CHECK(!c.intact()&&!r43::select(c));
   *ptr=&dummyTalent;CHECK(!r43::select(c));
   auto fg=LoadLibraryExW((root+L"SAN14_FogTrial.dll").c_str(),nullptr,DONT_RESOLVE_DLL_REFERENCES);
   CHECK(fg);
   *ptr=MenuUpdate(uintptr_t(fg)+courtFog::strategyOffset);
   auto log=[&](const wchar_t* name,const char* line){
     auto f=_wfopen((root+name).c_str(),L"wb");if(!f)return false;
     fputs(line,f);return !fclose(f);
   };
   CHECK(log(L"SAN14_FogStartup43.log","APPLIED: trial 31\n")&&log(L"SAN14_FogLoader6.log","SAN14_ApplyFog\n"));
   CHECK(r43::select(c)&&c.mode==M::AfterEditor&&c.inner==*ptr&&c.videoRoot==root);
   int prepared=0;auto prep=[&](const S&){++prepared;};
   CHECK(!r43::finish(c,2,*ptr,prep)&&!prepared);
   CHECK(r43::finish(c,2,fn,prep)&&prepared==1);
   put<MenuUpdate>(baseImage,r43::menuRva,&dummyNative);CHECK(!r43::sameOwner(c.expected));
   *ptr=native;CHECK(!r43::finish(c,2,fn,prep)&&prepared==1);
   *ptr=nullptr;FreeLibrary(fg);FreeLibrary(ed);
   puts("PASS editor 19.3 mapped fixture: native, fog, owner changes, rejected stale, null, cycle, foreign");
   return 0;
 }
 for(auto pkg:{F::Missing,F::MapOnly,F::Other,F::Fog21})for(int i=0;i<8;i++)
   CHECK(courtFog::expect(pkg,i&1,i&2,i&4)==(pkg==F::Fog21&&((i&1)||(i&6)==6)));
 if(argc==3&&!wcscmp(argv[1],L"--video-fixture")){
   using V=courtVideo::Result;
   S root=argv[2];if(root.back()!=L'\\')root+=L'\\';
   auto file=root+L"SAN14_AI_PreviousInput.dll";
   CHECK(courtFog::fingerprint(file)==courtVideo::videoHash);
   CHECK(courtFog::fingerprint(root+L"d3d11.dll")==courtVideo::seasonHash);
   CHECK(courtVideo::sprites(courtFog::fingerprint(root+L"d3d11_chain.dll")));
   CHECK(!courtVideo::sprites(courtFog::fingerprint(root+L"d3d11.dll")));
   CHECK(courtFog::identify(root+L"SAN14_FogTrial.dll")==F::Fog21);
   // Inspect a private, non-executable image. No mod entry point is called.
   auto f=CreateFileW(file.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
   CHECK(f!=INVALID_HANDLE_VALUE);
   auto map=CreateFileMappingW(f,nullptr,PAGE_READONLY|SEC_IMAGE_NO_EXECUTE,0,0,nullptr);
   CHECK(map);auto image=(BYTE*)MapViewOfFile(map,FILE_MAP_READ,0,0,0);CHECK(image);
   auto player=(HMODULE)image;
   CHECK(courtVideo::playerImage(player));
   CHECK(!courtVideo::playerImage(GetModuleHandleW(nullptr)));
   auto link=(void**)(image+0x4a3a0);
   MEMORY_BASIC_INFORMATION q{};CHECK(VirtualQuery(link,&q,sizeof q)&&q.Type==MEM_IMAGE);
   DWORD old{},tmp{};
   CHECK(VirtualProtect(link,sizeof(*link),PAGE_WRITECOPY,&old));
   void* render=&men[0],*native=&men[1],*custom=&men[2];
   *link=custom;
   CHECK(VirtualProtect(link,sizeof(*link),PAGE_READONLY,&tmp));
   CHECK(courtVideo::connectPlayer(player,render,native)==V::Unsupported&&*link==custom);
   CHECK(courtVideo::connectPlayer(player,custom,nullptr)==V::Unsupported);
   CHECK(courtVideo::connectPlayer(player,custom,custom)==V::Unsupported);
   CHECK(courtVideo::connectPlayer(player,custom,native)==V::Connected&&*link==native);
   CHECK(courtVideo::connectPlayer(player,custom,native)==V::Direct&&*link==native);
   CHECK(VirtualQuery(link,&q,sizeof q)&&q.Protect==PAGE_READONLY);
   CHECK(UnmapViewOfFile(image));CloseHandle(map);CloseHandle(f);
   CHECK(courtFog::fingerprint(file)==courtVideo::videoHash);
   puts("PASS cut-in 20261126 non-executing DLL image, private decoder only, unknown owner preserved, read-only restored, repeat safe");
   return 0;
 }
 if(argc==4&&!wcscmp(argv[1],L"--fogfiles")){
   CHECK(courtFog::identify(argv[2])==F::Fog21);
   CHECK(courtFog::identify(argv[3])==F::MapOnly);
   CHECK(courtFog::identify(L"TestHost.exe")!=F::Fog21);
   puts("PASS exact 4.9 Fog 2.1 and minimap files, no DLL execution");return 0;
 }
 CHECK(courtFog::outcome("SAN14_ApplyFog -> 1\n")==R::Pending);
 CHECK(courtFog::outcome("CORE31: DISABLED vtable conflict, slot_RVA=0x13D9458\nSKIPPED: model/UI vtable conflict.\n")==R::Skipped);
 CHECK(courtFog::outcome("APPLIED: trial 310\n")==R::Pending);
 CHECK(courtFog::outcome("ALREADY APPLIED: trial 31something")==R::Pending);
 CHECK(courtFog::outcome("APPLIED: trial 31 CAMERA CULL")==R::Applied);
 CHECK(courtFog::outcome("not APPLIED: trial 31\n")==R::Pending);
 CHECK(courtFog::outcome("\xef\xbb\xbf" "APPLIED: trial 31 \r\n")==R::Applied);
 CHECK(courtFog::outcome("SKIPPED: old\nALREADY APPLIED: trial 31\r\n")==R::Applied);
 CHECK(courtFog::outcome("APPLIED: trial 31\nSKIPPED: failed")==R::Skipped);
 const S lib=L"C:\\test\\SAN14_FogTrial.dll";
 CHECK(courtFog::matches(F::Fog21,lib,L"c:\\TEST\\SAN14_FogTrial.dll",0x3d220));
 CHECK(!courtFog::matches(F::Fog21,lib,L"C:\\test\\SAN14Mods\\Minimap\\SAN14_FogTrial.dll",0x3d220));
 CHECK(!courtFog::matches(F::Fog21,lib,lib,0x3d221));
 CHECK(!courtFog::matches(F::MapOnly,lib,lib,0x3d220));
 CHECK(!courtFog::matches(F::Other,lib,lib,0x3d220));
 CHECK(!courtFog::owns(F::Fog21,lib,&dummyTalent));
 CHECK(r43::plan(false,dummyNative,dummyNative,nullptr)==M::Alone);
 CHECK(r43::plan(true,dummyNative,dummyNative,nullptr)==M::Wait);
 CHECK(r43::plan(true,dummyTalent,dummyNative,dummyTalent)==M::AfterTalent);
 CHECK(r43::plan(false,dummyTalent,dummyNative,nullptr)==M::Conflict);
 static int fogCalls=0;auto fog=[](void* a,void* b,void* c,void* d){++fogCalls;dummyTalent(a,b,c,d);};
 for(auto base:{M::Alone,M::AfterTalent,M::Conflict,M::Wait}){
   CHECK(r43::decide(base,false,false,R::Pending,false,false,0)==base);
   for(auto delay:{0u,15000u,25000u,31900u,90000u,179000u}){
     CHECK(r43::decide(base,true,false,R::Pending,false,false,delay)==M::Wait);
     CHECK(r43::decide(base,true,false,R::Pending,true,false,delay)==M::Wait);
     CHECK(r43::decide(base,true,false,R::Applied,true,true,delay)==M::Wait);
   }
   CHECK(r43::decide(base,true,false,R::Skipped,true,false,550)==base);
 }
 CHECK(r43::decide(M::Conflict,true,true,R::Applied,true,false,499)==M::Wait);
 CHECK(r43::decide(M::Conflict,true,true,R::Applied,true,false,500)==M::AfterFog);
 CHECK(r43::decide(M::Conflict,true,false,R::Applied,true,false,500)==M::Conflict);
 CHECK(r43::decide(M::Conflict,true,true,R::Skipped,true,false,500)==M::Conflict);
 CHECK(r43::decide(M::Conflict,true,true,R::Pending,false,false,15000)==M::AfterFog);
 r43::Choice choice{M::AfterFog,+fog,r43::chainOK};
 CHECK(!r43::confirmed(choice,1,+fog)&&!r43::confirmed(choice,2,&dummyNative)&&r43::confirmed(choice,2,+fog));
 CHECK(r43::confirmed({M::AfterTalent,&dummyTalent,2},2,&dummyTalent));
 CHECK(r43::confirmed({M::Alone,&dummyNative,8},1,&dummyNative));
 int prepared=0;
 auto capture=[&](const S& path){if(path==lib)++prepared;};
 CHECK(r43::finish(choice,2,+fog,capture)&&!prepared);
 choice.videoRoot=lib;
 for(int status:{-1,0,1,3})CHECK(!r43::finish(choice,status,+fog,capture)&&!prepared);
 CHECK(!r43::finish(choice,2,&dummyTalent,capture)&&!prepared);
 CHECK(!r43::finish(choice,2,nullptr,capture)&&!prepared);
 CHECK(r43::finish(choice,2,+fog,capture)&&prepared==1);
 put<MenuUpdate>(baseImage,r43::menuRva,+fog);CHECK(r43::sameOwner(+fog));
 put<MenuUpdate>(baseImage,r43::menuRva,&dummyNative);CHECK(!r43::sameOwner(+fog));
 put<MenuUpdate>(baseImage,r43::menuRva,nullptr);
 auto saved=originalUpdate;originalUpdate=+fog;CHECK(!ready);
 CHECK(!courtEditor::matches(lib,lib,courtEditor::updateRva,"unverified"));
 CHECK(!courtEditor::unchanged(nullptr,&dummyNative,&dummyTalent));
 courtEditor::active=+[](){return true;};InterlockedExchange(&ready,1);
 update(baseImage,turn,fac,men);
 CHECK(fogCalls==1&&countNext==1&&received[0]==baseImage&&received[1]==turn&&received[2]==fac&&received[3]==men);
 courtEditor::active=nullptr;InterlockedExchange(&ready,0);fogCalls=countNext=0;
 update(baseImage,turn,fac,men);CHECK(fogCalls==1&&countNext==1&&received[0]==baseImage&&received[1]==turn&&received[2]==fac&&received[3]==men);
 originalUpdate=saved;countNext=0;
 wchar_t path[MAX_PATH]{},file[MAX_PATH]{};
 CHECK(GetTempPathW(MAX_PATH,path)&&GetTempFileNameW(path,L"fog",0,file));
 HANDLE h=CreateFileW(file,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,0,nullptr);
 DWORD wrote{};CHECK(h!=INVALID_HANDLE_VALUE&&WriteFile(h,"APPLIED: trial 31",17,&wrote,nullptr));CloseHandle(h);
 courtFog::Log log;FILETIME past{1,1},future{0,0x7fffffff};
 log.refresh(file,future);CHECK(log.text.empty());log.refresh(file,past);CHECK(courtFog::outcome(log.text)==R::Applied);
 CHECK(!log.refresh(file,past));auto sameStamp=log.stamp;
 h=CreateFileW(file,GENERIC_WRITE,0,nullptr,OPEN_EXISTING,0,nullptr);
 CHECK(h!=INVALID_HANDLE_VALUE&&SetFilePointer(h,0,nullptr,FILE_END)!=INVALID_SET_FILE_POINTER);
 CHECK(WriteFile(h,"\nSKIPPED: failed\n",17,&wrote,nullptr)&&SetFileTime(h,nullptr,nullptr,&sameStamp));CloseHandle(h);
 CHECK(log.refresh(file,past)&&courtFog::outcome(log.text)==R::Skipped);
 CHECK(log.refresh(file,future)&&log.text.empty());
 log.refresh(file,future);CHECK(log.text.empty());CHECK(DeleteFileW(file));
 puts("PASS 4.9 strategy load order, stale log, late input, deferred owner, unknown chain, exact forward once");
}
