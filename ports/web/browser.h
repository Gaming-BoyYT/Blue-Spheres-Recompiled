#include <QtPlugin>
#include <QtEndian>
Q_IMPORT_PLUGIN(QWasmIntegrationPlugin)
static Window *gameWindow;
static QCryptographicHash digest(QCryptographicHash::Sha256);
extern "C" EMSCRIPTEN_KEEPALIVE void receive(int kind,const char *data,int size){
  auto &w=*gameWindow;
  try{
    switch(kind){
    case 0: w.insertRom("/input.md");break;
    case 1: digest.reset();break;
    case 2: digest.addData(QByteArrayView(data,size));break;
    case 3:
      w.choice={unsigned(qFromBigEndian<quint64>(digest.result().constData())%128016000),false};
      w.showTitle(w.title.mode==Title::Ready?Title::Ready:Title::Locked);
      break;
    case 4: {
      auto code=readCode(QString::fromLatin1(data,size));
      if(!code){w.titleMessage("Invalid code");break;}
      w.choice=*code;
      w.title.digits=stageCode(w.choice.level,!w.choice.campaign);
      break;
    }
    }
  }catch(const std::exception&){w.titleMessage("Invalid ROM!");}
}
int main(int argc,char **argv){
  new QApplication(argc,argv);
  gameWindow=new Window;
  gameWindow->initTitle(false);
  gameWindow->showFullScreen();
  return 0;
}
