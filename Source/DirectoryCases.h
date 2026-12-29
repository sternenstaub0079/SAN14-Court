// Fixture: four simultaneous AI courts from the current frame. No commits.
{
 Context ctx{};CHECK(session(ctx));
 auto playerBook=published;playerBook.ok=true;playerBook.ruler=ctx.ruler;playerBook.force=ctx.fid;playerBook.date=dateAt(ctx);
 playerBook.king=L"본국";playerBook.unlock();
 const auto userHash=snapshot(published).checksum;
 auto* originalFrame=ai::live;
 auto books=directory::catalog(ctx,playerBook);
 CHECK(books.size()==5&&books[0].force==ctx.fid&&books[0].readOnly);
 auto other=playerBook;other.date--;CHECK(directory::catalog(ctx,other).size()==1);
 auto wrong=ctx;wrong.clock=nullptr;CHECK(directory::catalog(wrong,playerBook).size()==1);
 CHECK(!playerBook.readOnly&&!published.readOnly);
 directory::copy=std::move(books);directory::stamp=720;
 Model browser;
 CHECK(!directory::receive(721,browser)&&directory::receive(720,browser)&&!directory::receive(720,browser));
 CHECK(browser.b.force==ctx.fid&&browser.hit(469,42)==ForceMenu);
 int checked=0;
 for(int j=1;j<5;j++){
   CHECK(!browser.press(ForceMenu)&&browser.forceMenu);
   auto row=browser.forceRow(j);
   CHECK(browser.hit(row.x+10,row.y+10)==ForceRow+j);
   CHECK(!browser.press(ForceRow+j)&&!browser.forceMenu);
   const auto& b=browser.b;
   const auto& origin=of(j-1).book;
   CHECK(b.force==origin.force&&b.readOnly&&!origin.readOnly&&b.king==L"모의"&&b.head==origin.head&&b.hasHead());
   CHECK(b.realm()==j-1&&b.filled()==b.total()&&b.capacity()==b.total());
   CHECK(snapshot(b).checksum==snapshot(origin).checksum);
   for(int k=1;k<=N;k++)if(listed(b.realm(),k)){
      auto id=origin.office[k].who;
      CHECK(id>0&&b.office[k].who==id&&b.get(id)&&b.get(id)->name==origin.get(id)->name&&b.title(k)==origin.title(k));
      checked++;
   }
   for(int tab=0;tab<5;tab++){
      browser.press(Tab+browser.nav(tab));CHECK(browser.tab()==browser.nav(tab));
      for(int cmd:{Automatic,ReleaseAll,ReleaseTab,Records,Apply,Appoint,Yes,King,RankHelp,HanChoose,Recommend,Post})
         CHECK(!browser.press(cmd)&&!browser.mode&&!browser.wait&&!browser.pending());
      CHECK(snapshot(b).checksum==snapshot(origin).checksum);
   }
 }
 CHECK(checked==400&&browser.tab()==5&&browser.chooseForce(0)&&browser.tab()==5&&browser.b.force==ctx.fid);
 CHECK(ai::live==originalFrame&&snapshot(published).checksum==userHash);
 CHECK(browser.press(Back));
 browser.receive(playerBook,true);
 CHECK(!browser.canBrowse()&&!browser.b.readOnly&&!browser.forceMenu&&browser.directoryBooks.empty());
 puts("PASS read-only directory: player and 4 AI courts, 400 posts, all tabs, session guards, head and roster integrity");
}