#pragma once
// One selection at a time. No game addresses or editable records cross to the UI.
struct EstimateBox{
 unsigned ticket=0;
 bool queued=false,done=false;
 Request request{};
 LoyaltyView answer{};
 void clear(){queued=done=false;}
};
static EstimateBox estimateBox{};
static unsigned askEstimate(LONG gen,const Request& x){
 AcquireSRWLockExclusive(&lock);
 unsigned token=0;
 if(gen==serial&&!pending&&!available&&((!x.event&&permitted(published,x))||army::matches(published,x))){
    auto& box=estimateBox;
    if(!++box.ticket)++box.ticket;
    box.request=x;box.done=false;box.queued=true;token=box.ticket;
 }
 ReleaseSRWLockExclusive(&lock);
 return token;
}
static bool readEstimate(LONG gen,unsigned token,LoyaltyView& result){
 AcquireSRWLockShared(&lock);
 const bool yes=token&&serial==gen&&estimateBox.ticket==token&&estimateBox.done;
 if(yes)result=estimateBox.answer;
 ReleaseSRWLockShared(&lock);
 return yes;
}
// Only the strategy thread writes published during a modal session.
// Reuse the commit path through prepare(), never apply(), save or publish.
static bool estimateContext(Context& c){
 __try{
    if(!session(c)||!published.ok||detailWorld!=c.world||detailClock!=c.clock||detailForce!=c.force||
       c.fid!=published.force||c.ruler!=published.ruler||dateAt(c)!=published.date||
       !teamTable||teamLimit<2||teamLimit>6001)return false;
    c.people=teamTable;c.count=teamLimit;
    return true;
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-LoyaltyPreview",GetExceptionCode());return false;}
}
static army::Quote armyQuote(const LoyaltyBatch& plan){
 army::Quote q{};
 for(int i=0;i<plan.count;++i)if(!q.add(plan.edits[i].id,plan.edits[i].after))return {};
 q.seal();return q;
}
static LoyaltyView forecast(const Request& x){
 if(x.event==army::event){
    Context c{};Book next;LoyaltyBatch plan{};
    if(!estimateContext(c)||!army::build(published,x,next)||!plan.prepare(c,published,next))return {};
    LoyaltyView view{};view.quote=armyQuote(plan);return view;
 }
 Context c{};
 if(!estimateContext(c)||x.event||!permitted(published,x))return {};
 Book next=published;
 if(!change(next,x))return {};
 LoyaltyBatch plan{};
 if(!plan.prepare(c,published,next,&x))return {};
 auto result=[&](int id){
    if(!id)return -1;
    for(int i=0;i<plan.count;++i)if(id==plan.edits[i].id)return int(plan.edits[i].after);
    return published.get(id)->loyal;
 };
 return {result(x.person),result(x.incumbent)};
}
// Called by tick with lock held. Do not hold it across a native loyalty calculation.
static bool calculateEstimate(LONG gen){
 const unsigned token=estimateBox.ticket;
 const Request x=estimateBox.request;
 estimateBox.queued=false;
 ReleaseSRWLockExclusive(&lock);
 LoyaltyView answer{};
 try{answer=forecast(x);}catch(...){answer={};}
 AcquireSRWLockExclusive(&lock);
 const bool publish=serial==gen&&!pending&&!available&&estimateBox.ticket==token;
 if(publish){estimateBox.answer=answer;estimateBox.done=true;}
 ReleaseSRWLockExclusive(&lock);
 return publish;
}
