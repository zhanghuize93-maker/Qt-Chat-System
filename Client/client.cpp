#include "client.h"
using namespace Wire;

template<class Callback>
static QPushButton *button(QBoxLayout *layout,QString title,Callback callback) {
    auto b=new QPushButton(title);
    layout->addWidget(b);
    QObject::connect(b,&QPushButton::clicked,b,callback);
    return b;
}

Client::Client() {
    setWindowTitle("文件客户端");
    auto root=new QVBoxLayout(this);
    root->addWidget(login);
    root->addWidget(desk);
    root->addWidget(status);
    desk->hide();
    status->setTextFormat(Qt::PlainText);
    location->setTextFormat(Qt::PlainText);
    location->setWordWrap(true);
    auto form=new QFormLayout(login);
    password->setEchoMode(QLineEdit::Password);
    account->setMaxLength(32);
    password->setMaxLength(128);
    form->addRow("用户名",account);
    form->addRow("密码",password);
    auto actions=new QHBoxLayout;
    form->addRow(actions);
    auto auth=[this](quint32 type) {
        if (account->text().trimmed().isEmpty() || password->text().isEmpty()) {
            status->setText("请填写用户名和密码");
            return;
        }
        QJsonObject data{{"name",account->text().trimmed()},{"password",password->text()}};
        if (socket.state()==QTcpSocket::ConnectedState) return request(type,data);
        Config cfg;
        if (!cfg.load(":/client.config")) return status->setText("连接配置错误");
        login->setEnabled(false);
        status->setText("正在连接…");
        pendingAuth=type;
        credentials=data;
        socket.connectToHost(cfg.address,cfg.port);
    };
    button(actions,"注册",[auth]{ auth(Register); });
    auto submit=button(actions,"登录",[auth]{ auth(Login); });
    connect(password,&QLineEdit::returnPressed,submit,&QPushButton::click);
    auto layout=new QVBoxLayout(desk);
    auto bar=new QHBoxLayout;
    layout->addWidget(location);
    layout->addLayout(bar);
    auto body=new QHBoxLayout;
    layout->addLayout(body,1);
    body->addWidget(files,3);
    auto people=new QVBoxLayout;
    body->addLayout(people,1);
    people->addWidget(new QLabel("在线用户"));
    people->addWidget(users);
    button(people,"刷新在线用户",[this]{request(Online);});
    button(people,"查找用户",[this]{
        auto name=QInputDialog::getText(this,"查找用户","用户名").trimmed();
        if (!name.isEmpty()) request(Find,{{"name",name}});
    });
    button(bar,"返回",[this]{refresh(current.section('/',0,-2));});
    button(bar,"刷新",[this]{refresh(current);});
    button(bar,"新建文件夹",[this]{
        auto name=QInputDialog::getText(this,"新建文件夹","文件夹名");
        if (!name.isEmpty()) request(Mkdir,{{"name",name}});
    });
    button(bar,"重命名",[this]{
        if (!files->currentItem()) return;
        auto name=files->currentItem()->text();
        auto target=QInputDialog::getText(this,"重命名","新名称",QLineEdit::Normal,name);
        if (!target.isEmpty()) request(Rename,{{"name",name},{"target",target}});
    });
    button(bar,"删除",[this]{
        if (!files->currentItem()) return;
        auto name=files->currentItem()->text();
        if (QMessageBox::question(this,"确认删除","删除选中的文件或空文件夹？\n"+name)==QMessageBox::Yes)
            request(Remove,{{"name",name}});
    });
    uploadButton=button(bar,"上传",[this]{startUpload();});
    button(bar,"分享",[this]{
        if (!files->currentItem() || files->currentItem()->data(Qt::UserRole).toBool() ||
            !users->currentItem()) return status->setText("请选择一个文件和一位在线用户");
        request(Share,{{"name",files->currentItem()->text()},{"to",users->currentItem()->text()}});
    });
    connect(files,&QListWidget::itemDoubleClicked,this,[this](QListWidgetItem *item){
        if (item->data(Qt::UserRole).toBool())
            refresh(current.isEmpty()?item->text():current+"/"+item->text());
    });
    socket.setReadBufferSize(Limit+sizeof(Header));
    connect(&socket,&QTcpSocket::readyRead,this,[this]{
        receive(socket,[this](quint32 type,QJsonObject data,const QByteArray &){
            handle(type,data);
        });
    });
    connect(&socket,&QTcpSocket::bytesWritten,this,&Client::pump);
    connect(&socket,&QTcpSocket::connected,this,[this]{
        login->setEnabled(true);
        if (pendingAuth) {
            request(pendingAuth,credentials);
            pendingAuth=0;
            credentials={};
        }
    });
    connect(&socket,QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),this,[this]{
        login->setEnabled(true);
        pendingAuth=0;
        credentials={};
        if (socket.error()==QAbstractSocket::ConnectionRefusedError)
            status->setText("连接被拒绝，请先启动 Server 并保持运行");
        else
            status->setText(socket.errorString());
    });
    connect(&socket,&QTcpSocket::disconnected,this,[this]{
        resetUpload();
        files->clear();
        users->clear();
        current.clear();
        user.clear();
        location->clear();
        desk->hide();
        login->setEnabled(true);
        login->show();
        status->setText("连接已断开，请重新登录");
    });
    resize(360,170);
}

void Client::request(quint32 type,QJsonObject data) {
    if (socket.state()!=QTcpSocket::ConnectedState) return;
    if (!data.contains("path")) data["path"]=current;
    send(socket,type,encode(data));
}

void Client::refresh(QString path) {
    request(List,{{"path",path}});
}

void Client::startUpload() {
    QString path=QFileDialog::getOpenFileName(this,"选择上传文件");
    if (path.isEmpty() || user.isEmpty()) return;
    file.setFileName(path);
    if (!file.open(QIODevice::ReadOnly)) return status->setText(file.errorString());
    remaining=file.size();
    uploadButton->setEnabled(false);
    status->setText("正在上传…");
    request(Upload,{{"name",QFileInfo(path).fileName()},{"size",QString::number(remaining)}});
}

void Client::resetUpload() {
    sending=false;
    file.close();
    remaining=0;
    uploadButton->setEnabled(true);
}

void Client::pump() {
    while (sending && remaining && socket.bytesToWrite()<4*Block) {
        QByteArray bytes=file.read(qMin<qint64>(remaining,Block));
        if (bytes.isEmpty()) {
            resetUpload();
            request(Cancel);
            return status->setText("本地文件读取失败");
        }
        remaining-=bytes.size();
        send(socket,Chunk,bytes);
    }
    if (!remaining) sending=false;
}

void Client::handle(quint32 type,QJsonObject data) {
    if (type==Offer) {
        QString id=data["id"].toString();
        QString prompt=data["from"].toString()+" 分享了 "+data["name"].toString()+"，保存到根目录？";
        auto box=new QMessageBox(QMessageBox::Question,"文件分享",prompt,
                                 QMessageBox::Yes|QMessageBox::No,this);
        box->setTextFormat(Qt::PlainText);
        box->setAttribute(Qt::WA_DeleteOnClose);
        connect(box,&QMessageBox::finished,this,[this,id](int result){
            request(Accept,{{"id",id},{"accept",result==QMessageBox::Yes}});
        });
        connect(&socket,&QTcpSocket::disconnected,box,&QMessageBox::reject);
        box->open();
        return;
    }
    quint32 action=type-1;
    if (!data["ok"].toBool()) {
        if (action==Upload || action==Chunk) resetUpload();
        if (action==Login) return status->setText("登录失败，请检查账号、密码或在线状态");
        if (action==Register) return status->setText("注册失败，请检查用户名是否已存在");
        if (action==Accept) return status->setText("分享未接受或保存失败");
        return status->setText("操作失败，请检查名称、重名文件或目录是否为空");
    }
    switch (action) {
    case Register: status->setText("注册成功，请登录"); break;
    case Login:
        user=data["name"].toString();
        password->clear();
        login->hide();
        desk->show();
        resize(800,480);
        status->setText("已登录  "+user);
        refresh("");
        request(Online);
        break;
    case Find: {
        int value=data["status"].toInt();
        status->setText(value==1?"用户在线":value==0?"用户离线":"用户不存在");
        break;
    }
    case Online:
        users->clear();
        for (auto entry:data["users"].toArray())
            if (entry.toString()!=user) users->addItem(entry.toString());
        break;
    case List:
        current=data["path"].toString();
        location->setText("我的文件 / "+current);
        files->clear();
        for (auto entry:data["entries"].toArray()) {
            auto object=entry.toObject();
            bool dir=object["dir"].toBool();
            auto icon=style()->standardIcon(dir?QStyle::SP_DirIcon:QStyle::SP_FileIcon);
            auto item=new QListWidgetItem(icon,object["name"].toString(),files);
            item->setData(Qt::UserRole,dir);
        }
        break;
    case Upload:
        if (remaining) { sending=true; pump(); break; }
        // Empty files are committed in the initial response.
        Q_FALLTHROUGH();
    case Chunk:
        resetUpload();
        status->setText("上传完成");
        refresh(current);
        break;
    case Share: status->setText("已发送分享邀请"); break;
    case Mkdir: case Rename: case Remove: case Accept:
        status->setText("操作成功");
        refresh(current);
        break;
    }
}

Client::~Client() {
    // The socket outlives the file member. Stop callbacks before teardown.
    socket.disconnect();
    socket.abort();
}
