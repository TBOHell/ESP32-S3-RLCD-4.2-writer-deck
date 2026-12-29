#pragma once
// Exactly one snapshot is owned by the worker from notification through completion.
TaskHandle_t writerTask=nullptr;
QueueHandle_t resultQueue=nullptr;
std::string snapshot;

void writerLoop(void*){
  for(;;){
    ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
    bool ok=commitOrRemount(snapshot);
    xQueueSend(resultQueue,&ok,portMAX_DELAY);
  }
}
bool startWriter(){
  resultQueue=xQueueCreate(1,sizeof(bool));
  return resultQueue&&xTaskCreate(writerLoop,"draft",8192,nullptr,1,&writerTask)==pdPASS;
}
void beginSave(){
  encodeDraft(snapshot);
  saves.start();
  xTaskNotifyGive(writerTask);
}
