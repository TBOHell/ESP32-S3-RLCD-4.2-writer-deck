#pragma once
inline bool sleepReady(bool requested,bool unsaved,bool queued,bool held){
  return requested&&!unsaved&&!queued&&!held;
}
inline bool trustedLink(bool secure,bool encrypted,bool authenticated){
  return secure&&encrypted&&authenticated;
}
