/********************************************************************************
** Form generated from reading UI file 'configwindow.ui'
**
** Created by: Qt User Interface Compiler version 6.8.3
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_CONFIGWINDOW_H
#define UI_CONFIGWINDOW_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QAbstractButton>
#include <QtWidgets/QApplication>
#include <QtWidgets/QButtonGroup>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QDialog>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QRadioButton>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QTextBrowser>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_ConfigWindow
{
public:
    QDialogButtonBox *buttonBox;
    QLineEdit *outputPathTB;
    QLabel *label;
    QPushButton *outputButton;
    QTabWidget *configTabs;
    QWidget *aboutTab;
    QLabel *label_2;
    QLabel *label_3;
    QLabel *label_4;
    QLabel *streamControlLabel;
    QWidget *tab;
    QTextBrowser *textBrowser_2;
    QWidget *qtTab;
    QLabel *qtLabel;
    QLabel *label_5;
    QLabel *qtLabel_2;
    QPushButton *aboutQtButton;
    QWidget *licenseTab;
    QTextBrowser *textBrowser;
    QCheckBox *CDATACheckBox;
    QLabel *label_6;
    QLineEdit *layoutPathTB;
    QPushButton *layoutButton;
    QRadioButton *formatXML;
    QRadioButton *formatJSON;
    QRadioButton *formatBoth;
    QLabel *label_7;
    QCheckBox *altHotkeyCheckbox;
    QCheckBox *outputRelativePathCheckBox;
    QCheckBox *layoutRelativePathCheckBox;
    QCheckBox *darkModeCheckbox;
    QCheckBox *websocketCheckbox;
    QLabel *label_8;
    QSpinBox *websocketPortSB;
    QLabel *websocketPasswordLabel;
    QLineEdit *websocketPasswordLE;
    QCheckBox *websocketControlDisable;
    QButtonGroup *formatGroup;

    void setupUi(QDialog *ConfigWindow)
    {
        if (ConfigWindow->objectName().isEmpty())
            ConfigWindow->setObjectName("ConfigWindow");
        ConfigWindow->resize(400, 520);
        ConfigWindow->setMinimumSize(QSize(400, 520));
        ConfigWindow->setMaximumSize(QSize(400, 520));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/StreamControl/icons/fugue/bonus/icons-24/gear.png"), QSize(), QIcon::Mode::Normal, QIcon::State::Off);
        ConfigWindow->setWindowIcon(icon);
        buttonBox = new QDialogButtonBox(ConfigWindow);
        buttonBox->setObjectName("buttonBox");
        buttonBox->setGeometry(QRect(240, 270, 141, 30));
        QFont font;
        font.setPointSize(10);
        buttonBox->setFont(font);
        buttonBox->setOrientation(Qt::Orientation::Horizontal);
        buttonBox->setStandardButtons(QDialogButtonBox::StandardButton::Cancel|QDialogButtonBox::StandardButton::Ok);
        outputPathTB = new QLineEdit(ConfigWindow);
        outputPathTB->setObjectName("outputPathTB");
        outputPathTB->setGeometry(QRect(20, 30, 281, 20));
        outputPathTB->setReadOnly(true);
        label = new QLabel(ConfigWindow);
        label->setObjectName("label");
        label->setGeometry(QRect(20, 0, 351, 31));
        outputButton = new QPushButton(ConfigWindow);
        outputButton->setObjectName("outputButton");
        outputButton->setGeometry(QRect(310, 30, 71, 23));
        configTabs = new QTabWidget(ConfigWindow);
        configTabs->setObjectName("configTabs");
        configTabs->setGeometry(QRect(10, 300, 381, 200));
        aboutTab = new QWidget();
        aboutTab->setObjectName("aboutTab");
        label_2 = new QLabel(aboutTab);
        label_2->setObjectName("label_2");
        label_2->setGeometry(QRect(10, 10, 101, 101));
        label_2->setPixmap(QPixmap(QString::fromUtf8(":/StreamControl/icons/sclogo.png")));
        label_2->setScaledContents(true);
        label_3 = new QLabel(aboutTab);
        label_3->setObjectName("label_3");
        label_3->setGeometry(QRect(130, 30, 151, 80));
        QFont font1;
        font1.setPointSize(8);
        label_3->setFont(font1);
        label_3->setTextFormat(Qt::TextFormat::RichText);
        label_3->setWordWrap(true);
        label_3->setOpenExternalLinks(true);
        label_4 = new QLabel(aboutTab);
        label_4->setObjectName("label_4");
        label_4->setGeometry(QRect(20, 110, 341, 61));
        label_4->setFont(font1);
        label_4->setTextFormat(Qt::TextFormat::RichText);
        label_4->setWordWrap(true);
        label_4->setOpenExternalLinks(true);
        streamControlLabel = new QLabel(aboutTab);
        streamControlLabel->setObjectName("streamControlLabel");
        streamControlLabel->setGeometry(QRect(130, 10, 141, 21));
        streamControlLabel->setTextFormat(Qt::TextFormat::PlainText);
        streamControlLabel->setWordWrap(true);
        configTabs->addTab(aboutTab, QString());
        tab = new QWidget();
        tab->setObjectName("tab");
        textBrowser_2 = new QTextBrowser(tab);
        textBrowser_2->setObjectName("textBrowser_2");
        textBrowser_2->setGeometry(QRect(10, 10, 351, 151));
        configTabs->addTab(tab, QString());
        qtTab = new QWidget();
        qtTab->setObjectName("qtTab");
        qtLabel = new QLabel(qtTab);
        qtLabel->setObjectName("qtLabel");
        qtLabel->setGeometry(QRect(150, 40, 221, 16));
        label_5 = new QLabel(qtTab);
        label_5->setObjectName("label_5");
        label_5->setGeometry(QRect(10, 37, 131, 96));
        label_5->setPixmap(QPixmap(QString::fromUtf8(":/StreamControl/images/Qt-logo.png")));
        label_5->setScaledContents(true);
        qtLabel_2 = new QLabel(qtTab);
        qtLabel_2->setObjectName("qtLabel_2");
        qtLabel_2->setGeometry(QRect(150, 60, 221, 40));
        qtLabel_2->setFont(font1);
        aboutQtButton = new QPushButton(qtTab);
        aboutQtButton->setObjectName("aboutQtButton");
        aboutQtButton->setGeometry(QRect(150, 110, 75, 23));
        aboutQtButton->setStyleSheet(QString::fromUtf8(""));
        aboutQtButton->setFlat(false);
        configTabs->addTab(qtTab, QString());
        licenseTab = new QWidget();
        licenseTab->setObjectName("licenseTab");
        textBrowser = new QTextBrowser(licenseTab);
        textBrowser->setObjectName("textBrowser");
        textBrowser->setGeometry(QRect(10, 10, 351, 151));
        configTabs->addTab(licenseTab, QString());
        CDATACheckBox = new QCheckBox(ConfigWindow);
        CDATACheckBox->setObjectName("CDATACheckBox");
        CDATACheckBox->setGeometry(QRect(20, 110, 361, 31));
        QFont font2;
        font2.setPointSize(9);
        CDATACheckBox->setFont(font2);
        label_6 = new QLabel(ConfigWindow);
        label_6->setObjectName("label_6");
        label_6->setGeometry(QRect(20, 50, 351, 31));
        layoutPathTB = new QLineEdit(ConfigWindow);
        layoutPathTB->setObjectName("layoutPathTB");
        layoutPathTB->setGeometry(QRect(20, 80, 281, 20));
        layoutPathTB->setReadOnly(true);
        layoutButton = new QPushButton(ConfigWindow);
        layoutButton->setObjectName("layoutButton");
        layoutButton->setGeometry(QRect(310, 80, 71, 23));
        formatXML = new QRadioButton(ConfigWindow);
        formatGroup = new QButtonGroup(ConfigWindow);
        formatGroup->setObjectName("formatGroup");
        formatGroup->addButton(formatXML);
        formatXML->setObjectName("formatXML");
        formatXML->setGeometry(QRect(120, 155, 50, 17));
        formatJSON = new QRadioButton(ConfigWindow);
        formatGroup->addButton(formatJSON);
        formatJSON->setObjectName("formatJSON");
        formatJSON->setGeometry(QRect(180, 155, 61, 17));
        formatBoth = new QRadioButton(ConfigWindow);
        formatGroup->addButton(formatBoth);
        formatBoth->setObjectName("formatBoth");
        formatBoth->setGeometry(QRect(250, 155, 61, 17));
        label_7 = new QLabel(ConfigWindow);
        label_7->setObjectName("label_7");
        label_7->setGeometry(QRect(20, 155, 101, 16));
        altHotkeyCheckbox = new QCheckBox(ConfigWindow);
        altHotkeyCheckbox->setObjectName("altHotkeyCheckbox");
        altHotkeyCheckbox->setGeometry(QRect(20, 240, 361, 31));
        altHotkeyCheckbox->setFont(font2);
        outputRelativePathCheckBox = new QCheckBox(ConfigWindow);
        outputRelativePathCheckBox->setObjectName("outputRelativePathCheckBox");
        outputRelativePathCheckBox->setGeometry(QRect(220, 0, 111, 31));
        layoutRelativePathCheckBox = new QCheckBox(ConfigWindow);
        layoutRelativePathCheckBox->setObjectName("layoutRelativePathCheckBox");
        layoutRelativePathCheckBox->setGeometry(QRect(220, 50, 111, 31));
        darkModeCheckbox = new QCheckBox(ConfigWindow);
        darkModeCheckbox->setObjectName("darkModeCheckbox");
        darkModeCheckbox->setGeometry(QRect(20, 270, 211, 31));
        darkModeCheckbox->setFont(font2);
        websocketCheckbox = new QCheckBox(ConfigWindow);
        websocketCheckbox->setObjectName("websocketCheckbox");
        websocketCheckbox->setGeometry(QRect(20, 181, 171, 31));
        websocketCheckbox->setFont(font2);
        label_8 = new QLabel(ConfigWindow);
        label_8->setObjectName("label_8");
        label_8->setGeometry(QRect(260, 187, 41, 16));
        websocketPortSB = new QSpinBox(ConfigWindow);
        websocketPortSB->setObjectName("websocketPortSB");
        websocketPortSB->setGeometry(QRect(300, 184, 70, 22));
        websocketPortSB->setMaximum(65535);
        websocketPortSB->setValue(41236);
        websocketPasswordLabel = new QLabel(ConfigWindow);
        websocketPasswordLabel->setObjectName("websocketPasswordLabel");
        websocketPasswordLabel->setGeometry(QRect(170, 214, 61, 16));
        websocketPasswordLE = new QLineEdit(ConfigWindow);
        websocketPasswordLE->setObjectName("websocketPasswordLE");
        websocketPasswordLE->setGeometry(QRect(230, 212, 141, 20));
        websocketPasswordLE->setEchoMode(QLineEdit::EchoMode::Password);
        websocketControlDisable = new QCheckBox(ConfigWindow);
        websocketControlDisable->setObjectName("websocketControlDisable");
        websocketControlDisable->setGeometry(QRect(20, 207, 111, 31));
        label->raise();
        outputPathTB->raise();
        outputRelativePathCheckBox->raise();
        outputButton->raise();
        configTabs->raise();
        label_6->raise();
        layoutPathTB->raise();
        layoutRelativePathCheckBox->raise();
        layoutButton->raise();
        CDATACheckBox->raise();
        formatXML->raise();
        formatJSON->raise();
        formatBoth->raise();
        label_7->raise();
        altHotkeyCheckbox->raise();
        buttonBox->raise();
        darkModeCheckbox->raise();
        websocketCheckbox->raise();
        label_8->raise();
        websocketPortSB->raise();
        websocketPasswordLabel->raise();
        websocketPasswordLE->raise();
        websocketControlDisable->raise();
        QWidget::setTabOrder(outputPathTB, outputRelativePathCheckBox);
        QWidget::setTabOrder(outputRelativePathCheckBox, outputButton);
        QWidget::setTabOrder(outputButton, layoutPathTB);
        QWidget::setTabOrder(layoutPathTB, layoutRelativePathCheckBox);
        QWidget::setTabOrder(layoutRelativePathCheckBox, layoutButton);
        QWidget::setTabOrder(layoutButton, CDATACheckBox);
        QWidget::setTabOrder(CDATACheckBox, formatXML);
        QWidget::setTabOrder(formatXML, formatJSON);
        QWidget::setTabOrder(formatJSON, formatBoth);
        QWidget::setTabOrder(formatBoth, websocketCheckbox);
        QWidget::setTabOrder(websocketCheckbox, websocketPortSB);
        QWidget::setTabOrder(websocketPortSB, websocketPasswordLE);
        QWidget::setTabOrder(websocketPasswordLE, websocketControlDisable);
        QWidget::setTabOrder(websocketControlDisable, altHotkeyCheckbox);
        QWidget::setTabOrder(altHotkeyCheckbox, darkModeCheckbox);
        QWidget::setTabOrder(darkModeCheckbox, configTabs);
        QWidget::setTabOrder(configTabs, textBrowser);
        QWidget::setTabOrder(textBrowser, textBrowser_2);
        QWidget::setTabOrder(textBrowser_2, aboutQtButton);

        retranslateUi(ConfigWindow);
        QObject::connect(buttonBox, &QDialogButtonBox::accepted, ConfigWindow, qOverload<>(&QDialog::accept));
        QObject::connect(buttonBox, &QDialogButtonBox::rejected, ConfigWindow, qOverload<>(&QDialog::reject));

        configTabs->setCurrentIndex(3);
        aboutQtButton->setDefault(false);


        QMetaObject::connectSlotsByName(ConfigWindow);
    } // setupUi

    void retranslateUi(QDialog *ConfigWindow)
    {
        ConfigWindow->setWindowTitle(QCoreApplication::translate("ConfigWindow", "Configuration", nullptr));
        label->setText(QCoreApplication::translate("ConfigWindow", "XML/JSON Path", nullptr));
        outputButton->setText(QCoreApplication::translate("ConfigWindow", "Browse", nullptr));
        label_2->setText(QString());
        label_3->setText(QCoreApplication::translate("ConfigWindow", "<html><head/><body><p>Copyright \302\251 2012-2026<br/>Yu Sheng &quot;Farpenoodle&quot; Tan </p><p><a href=\"http://www.farpnut.net\"><span style=\" text-decoration: underline; color:#0000ff;\">http://www.farpnut.net</span></a></p></body></html>", nullptr));
        label_4->setText(QCoreApplication::translate("ConfigWindow", "<html><head/><body><p><a href=\"http://p.yusukekamiyamane.com/\"><span style=\" text-decoration: underline; color:#0000ff;\">Fugue Icons</span></a> \302\251 2013 Yusuke Kamiyamane. All rights reserved.</p><p><a href=\"https://github.com/pipacs/o2\"><span style=\" text-decoration: underline; color:#0000ff;\">O2</span></a> \302\251 2012, Akos Polster. All rights reserved.</p></body></html>", nullptr));
        streamControlLabel->setText(QCoreApplication::translate("ConfigWindow", "StreamControl", nullptr));
        configTabs->setTabText(configTabs->indexOf(aboutTab), QCoreApplication::translate("ConfigWindow", "About", nullptr));
        textBrowser_2->setHtml(QCoreApplication::translate("ConfigWindow", "<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.0//EN\" \"http://www.w3.org/TR/REC-html40/strict.dtd\">\n"
"<html><head><meta name=\"qrichtext\" content=\"1\" /><meta charset=\"utf-8\" /><style type=\"text/css\">\n"
"p, li { white-space: pre-wrap; }\n"
"hr { height: 1px; border-width: 0; }\n"
"li.unchecked::marker { content: \"\\2610\"; }\n"
"li.checked::marker { content: \"\\2612\"; }\n"
"</style></head><body style=\" font-family:'Segoe UI'; font-size:9pt; font-weight:400; font-style:normal;\">\n"
"<p style=\" margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-family:'MS Shell Dlg 2'; font-size:8pt;\">Dodgepong - Initial Combobox implementation</span></p>\n"
"<p style=\" margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-family:'MS Shell Dlg 2'; font-size:8pt;\">ajclarke - Reload layout button/Challonge Widget/Settings Refactor<br />c3r1c3 - OS X compatibility<"
                        "/span></p>\n"
"<p style=\" margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-family:'MS Shell Dlg 2'; font-size:8pt;\">MiggL - GNU/Linux compatibility / smash.gg Widget / Font Size</span></p>\n"
"<p style=\" margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-family:'MS Shell Dlg 2'; font-size:8pt;\">Savestate2A03 - Combobox swap/reset</span></p>\n"
"<p style=\" margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-family:'MS Shell Dlg 2'; font-size:8pt;\">hperrin - Hotkeys for Combobox Navigation</span></p></body></html>", nullptr));
        configTabs->setTabText(configTabs->indexOf(tab), QCoreApplication::translate("ConfigWindow", "Contributors", nullptr));
        qtLabel->setText(QCoreApplication::translate("ConfigWindow", "This program uses Qt version", nullptr));
        label_5->setText(QString());
        qtLabel_2->setText(QCoreApplication::translate("ConfigWindow", "\302\251 The Qt Company Ltd\n"
"and other contributors.", nullptr));
        aboutQtButton->setText(QCoreApplication::translate("ConfigWindow", "More", nullptr));
        configTabs->setTabText(configTabs->indexOf(qtTab), QCoreApplication::translate("ConfigWindow", "Qt", nullptr));
        textBrowser->setHtml(QCoreApplication::translate("ConfigWindow", "<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.0//EN\" \"http://www.w3.org/TR/REC-html40/strict.dtd\">\n"
"<html><head><meta name=\"qrichtext\" content=\"1\" /><meta charset=\"utf-8\" /><style type=\"text/css\">\n"
"p, li { white-space: pre-wrap; }\n"
"hr { height: 1px; border-width: 0; }\n"
"li.unchecked::marker { content: \"\\2610\"; }\n"
"li.checked::marker { content: \"\\2612\"; }\n"
"</style></head><body style=\" font-family:'Segoe UI'; font-size:9pt; font-weight:400; font-style:normal;\">\n"
"<p style=\" margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-family:'MS Shell Dlg 2'; font-size:8pt;\">Original work Copyright (c) 2012-2026, Tan Yu Sheng</span></p>\n"
"<p style=\" margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-family:'MS Shell Dlg 2'; font-size:8pt;\">Modified work Copyright (c) 2019, Miguel M\303\274ller</span></p>\n"
"<p style=\" margin-top"
                        ":0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-family:'MS Shell Dlg 2'; font-size:8pt;\">All rights reserved.</span></p>\n"
"<p style=\"-qt-paragraph-type:empty; margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px; font-family:'MS Shell Dlg 2'; font-size:8pt;\"><br /></p>\n"
"<p style=\" margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-family:'MS Shell Dlg 2'; font-size:8pt;\">Redistribution and use in source and binary forms, with or without</span></p>\n"
"<p style=\" margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-family:'MS Shell Dlg 2'; font-size:8pt;\">modification, are permitted provided that the following conditions are met:</span></p>\n"
"<p style=\"-qt-paragraph-type:empty; margin-top:0px; margin-bottom:0px; margin-left"
                        ":0px; margin-right:0px; -qt-block-indent:0; text-indent:0px; font-family:'MS Shell Dlg 2'; font-size:8pt;\"><br /></p>\n"
"<p style=\" margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-family:'MS Shell Dlg 2'; font-size:8pt;\">1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.</span></p>\n"
"<p style=\" margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-family:'MS Shell Dlg 2'; font-size:8pt;\">2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.</span></p>\n"
"<p style=\"-qt-paragraph-type:empty; margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px; font-family:'MS Shell Dlg 2'"
                        "; font-size:8pt;\"><br /></p>\n"
"<p style=\" margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-family:'MS Shell Dlg 2'; font-size:8pt;\">THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS &quot;AS IS&quot; AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)  HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.</span></p></body></html>", nullptr));
        configTabs->setTabText(configTabs->indexOf(licenseTab), QCoreApplication::translate("ConfigWindow", "License", nullptr));
        CDATACheckBox->setText(QCoreApplication::translate("ConfigWindow", "Use CDATA (Useful if you want to use html tags in your SWFs.)\n"
"Do not check if you want to use with XSplit title plugin.", nullptr));
        label_6->setText(QCoreApplication::translate("ConfigWindow", "Layout File", nullptr));
        layoutButton->setText(QCoreApplication::translate("ConfigWindow", "Browse", nullptr));
        formatXML->setText(QCoreApplication::translate("ConfigWindow", "&XML", nullptr));
        formatJSON->setText(QCoreApplication::translate("ConfigWindow", "&JSON", nullptr));
        formatBoth->setText(QCoreApplication::translate("ConfigWindow", "Both", nullptr));
        label_7->setText(QCoreApplication::translate("ConfigWindow", "Output Format:", nullptr));
        altHotkeyCheckbox->setText(QCoreApplication::translate("ConfigWindow", "Use alternative hotkey handling if default doesn't work.", nullptr));
        outputRelativePathCheckBox->setText(QCoreApplication::translate("ConfigWindow", "Relative Path", nullptr));
        layoutRelativePathCheckBox->setText(QCoreApplication::translate("ConfigWindow", "Relative Path", nullptr));
        darkModeCheckbox->setText(QCoreApplication::translate("ConfigWindow", "Dark Mode (Restart to take effect)", nullptr));
        websocketCheckbox->setText(QCoreApplication::translate("ConfigWindow", "Web Socket Server", nullptr));
        label_8->setText(QCoreApplication::translate("ConfigWindow", "Port", nullptr));
        websocketPasswordLabel->setText(QCoreApplication::translate("ConfigWindow", " Password", nullptr));
#if QT_CONFIG(tooltip)
        websocketPasswordLE->setToolTip(QCoreApplication::translate("ConfigWindow", "Password that lets a websocket client set fields and press buttons. Leave empty to disable control.", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(tooltip)
        websocketControlDisable->setToolTip(QCoreApplication::translate("ConfigWindow", "Disable websocket remote control (password is kept)", nullptr));
#endif // QT_CONFIG(tooltip)
        websocketControlDisable->setText(QCoreApplication::translate("ConfigWindow", "Disable Control", nullptr));
    } // retranslateUi

};

namespace Ui {
    class ConfigWindow: public Ui_ConfigWindow {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_CONFIGWINDOW_H
