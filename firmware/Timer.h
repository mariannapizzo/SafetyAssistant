#ifndef Timer_h
#define Timer_h
class Timer{
  private:
  int tempo; // tempo impostato per il timer
  unsigned long t1, dt;
  int attivo =0;
  public:
   Timer();
   void set(int); //per impotare il timer con il tempo voluto
   int check(); 
};
 Timer:: Timer(){
  attivo=0; //indica il momento in cui il mio timer è scattato
 }
void  Timer:: set(int n){// n è il tempo di impostazione del timer
  tempo=n;
  t1=millis();
  attivo=1; //il timer è attivo
}
int  Timer:: check() {
  int ret=0;
  if (attivo==1) 
  {
    dt=millis()-t1;
    if (dt>=tempo){
      ret=1;
      attivo=0;
    }else{
      ret=0;
    }
  }
  return ret;
}

#endif Timer_h
