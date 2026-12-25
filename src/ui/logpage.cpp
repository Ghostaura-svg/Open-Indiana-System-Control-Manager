#include "window.h"
#include <QtWidgets>
#include <QtConcurrent/QtConcurrentRun>
void Window::logsPage(){
    auto layout=page("Logs & events",QStyle::SP_FileDialogDetailedView);
    auto source=new QComboBox;
    source->addItems(Monitor::sources());
    source->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    layout->addWidget(source);
    auto bar=new QHBoxLayout;
    layout->addLayout(bar);
    auto search=new QLineEdit;
    search->setPlaceholderText("Search message, date or service");
    auto filter=new QComboBox;
    filter->addItems({"All lines","Error keywords","Warning keywords"});
    auto reload=new QPushButton("Load");
    auto save=new QPushButton("Export selection");
    bar->addWidget(search,1);
    bar->addWidget(filter);
    bar->addWidget(reload);
    bar->addWidget(save);
    auto state=new QLabel("Choose a log and press Load · latest 256 KiB");
    state->setTextFormat(Qt::PlainText);
    layout->addWidget(state);
    auto output=new QPlainTextEdit;
    output->setReadOnly(true);
    output->setMinimumHeight(320);
    output->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    layout->addWidget(output);
    save->setEnabled(false);
    connect(output,&QPlainTextEdit::copyAvailable,save,&QPushButton::setEnabled);
    auto render=[=]{
        if(reader.isRunning() || !reader.isFinished() || reader.future().resultCount()==0) return;
        auto data=reader.result();
        if(!data.error.isEmpty()){state->setText("Cannot read · "+data.error);return;}
        auto lines=Monitor::select(data.text,search->text(),filter->currentIndex());
        output->setPlainText(lines.join("\n"));
        output->moveCursor(QTextCursor::End);
        state->setText(QString("%1 matching lines · latest 256 KiB · select text to export").arg(lines.size()));
    };
    auto load=[=]{
        if(reader.isRunning()) return;
        auto path=source->currentText();
        source->setEnabled(false);
        reload->setEnabled(false);
        output->clear();
        state->setText("Reading…");
        reader.setFuture(QtConcurrent::run([path]{return Monitor::tail(path);}));
    };
    connect(&reader,&QFutureWatcher<Monitor::Reading>::finished,this,[=]{
        source->setEnabled(true);
        reload->setEnabled(true);
        render();
    });
    connect(reload,&QPushButton::clicked,this,load);
    connect(source,&QComboBox::currentTextChanged,this,load);
    connect(filter,&QComboBox::currentTextChanged,this,render);
    connect(search,&QLineEdit::textChanged,this,render);
    connect(save,&QPushButton::clicked,this,[=]{
        auto text=output->textCursor().selectedText().replace(QChar::ParagraphSeparator,'\n');
        if(text.isEmpty()) return;
        auto path=QFileDialog::getSaveFileName(this,"Export selected log text","events.txt");
        if(path.isEmpty()) return;
        Monitor::Report selection{source->currentText(),QDateTime::currentDateTime().toString(Qt::ISODate),{{text}}};
        auto error=selection.save(path,"txt");
        state->setText(error.isEmpty()?"Saved · "+path:error);
    });
}
