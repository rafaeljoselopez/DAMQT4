//  Copyright 2008-2026, Jaime Fernandez Rico, Rafael Lopez, Ignacio Ema,
//  Guillermo Ramirez, David Zorrilla, Anmol Kumar, Sachin D. Yeole, Shridhar R. Gadre
//
//  This file is part of DAMQT.
//
//  DAMQT is free software: you can redistribute it and/or modify
//  it under the terms of the GNU General Public License as published by
//  the Free Software Foundation, either version 3 of the License, or
//  (at your option) any later version.
//
//  DAMQT is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.
//
//  You should have received a copy of the GNU General Public License
//  along with DAMQT.  If not, see <http://www.gnu.org/licenses/>.
//
//------------------------------------------------------------------------
//	Implementation of class isosurface
//
//	File:   isosurface.cpp
//
//	Author: Rafael Lopez    (rafael.lopez@uam.es)
//
//	Last version: April 2018
//
#include <QtCore/qmath.h>

#include <QButtonGroup>
#include <QCheckBox>
#include <QColorDialog>
#include <QCoreApplication>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileDialog>
#include <QFontDialog>
#include <QGroupBox>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include "isosurface.h"
#include "CIsoSurface.h"
#include <limits>
#include <math.h>
#include <cmath>
#include "GlobalInfo.h"
#include <utility>

isosurface::isosurface(QWidget *parent)
    : QWidget(parent),
      surfcolor(245, 0, 0),
      oppositecolor(0, 0, 245),
      initialposition(200, 300)
{
    settranslucence(false);
    setvisible(true);
}

//isosurface::~isosurface() = default;

//  ------------------------------------------------------------------------------------------------------------------
//
//          Surface editor
//
//  ------------------------------------------------------------------------------------------------------------------

togglingGroupBox *isosurface::editisosurface(){
    if (!FRMisosurface)
        FRMisosurface = new togglingGroupBox();
    //        Contour value
    if (!myDoubleValidator)
        myDoubleValidator = new QDoubleValidator();
    myDoubleValidator->setLocale(QLocale::English);
    myDoubleValidator->setRange(contourRangeMin(),
                                contourRangeMax(), -1);

    if (!LBLcontourvalue)
        LBLcontourvalue = new QLabel(tr("Value")+":");

    if (!TXTcontourvalue)
        TXTcontourvalue = new LineEdit();

    TXTcontourvalue->setValidator(myDoubleValidator);
    TXTcontourvalue->setAlignment(Qt::AlignRight);

    connect(TXTcontourvalue, &LineEdit::textchanged,
            this, &isosurface::TXTcontourvalue_changed);
    if (!LBLscale)
        LBLscale = new QLabel(tr("Scale")+":");

    if (!RBTscalelog && !RBTscalelin) {
        RBTscalelog = new QRadioButton(tr("Logarithmic"));
        RBTscalelin = new QRadioButton(tr("Linear"));

        auto *scaleGroup = new QButtonGroup(FRMisosurface);
        scaleGroup->setExclusive(true);
        scaleGroup->addButton(RBTscalelog);
        scaleGroup->addButton(RBTscalelin);
    }

    RBTscalelog->setChecked(logarithmicScale);
    RBTscalelin->setChecked(!logarithmicScale);

    if (!SLDcontourvalue)
        SLDcontourvalue = new QSlider(Qt::Horizontal);

    SLDcontourvalue->setRange(0, 1000);

    connect(SLDcontourvalue, &QSlider::sliderPressed,
            this, &isosurface::SLDcontourvalue_pressed);

    connect(SLDcontourvalue, &QSlider::valueChanged,
            this, &isosurface::SLDcontourvalue_changed);

    connect(SLDcontourvalue, &QSlider::sliderReleased,
            this, &isosurface::SLDcontourvalue_released);

    if (!CHKbothsigns) {
        CHKbothsigns = new QCheckBox(tr("Both signs (+/-)"));

        CHKbothsigns->setToolTip(
            tr("Displays positive and negative isosurfaces "
               "with the same absolute contour value")
            );

        CHKbothsigns->setChecked(bothsigns);

        connect(CHKbothsigns, &QCheckBox::toggled,
                this, &isosurface::CHKbothsigns_changed);
    }

    if (!LBLsensitive)
        LBLsensitive = new QLabel(tr("Sensitiveness")+":");

    LBLsensitive->setVisible(logarithmicScale);

    if (!SPBsensitive)
        SPBsensitive = new QSpinBox();

    SPBsensitive->setMinimum(1);
    SPBsensitive->setMaximum(3);
    SPBsensitive->setMaximumWidth(50);
    SPBsensitive->setValue(logdlt);
    SPBsensitive->setVisible(logarithmicScale);

    updateContourControls();

    connect(SPBsensitive, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &isosurface::SPBsensitive_changed);

    connect(RBTscalelog, &QRadioButton::toggled,
            this, &isosurface::RBTscale_changed);

//        Surface color and type
    if (!FRMsurfcolor)
        FRMsurfcolor = new QGroupBox(tr("Color and type"));

    if (!BTNsurfcolor)
        BTNsurfcolor = new ColorButton(QIcon(":/images/colores48.png"),tr("Color"));
    BTNsurfcolor->setColor(&surfcolor);
    connect(BTNsurfcolor, SIGNAL(clicked()), this, SLOT(BTNsurfcolor_clicked()));

    if (!FRMsurftype)
        FRMsurftype = new QGroupBox(tr("Surface type"));

    if (!RBTsolidsurf) {
        RBTsolidsurf = new QRadioButton(tr("Solid surface"));

        connect(RBTsolidsurf, &QRadioButton::toggled,
                this, &isosurface::RBTsurftype_changed);
    }

    if (!RBTwiresurf)
        RBTwiresurf = new QRadioButton(tr("Wire frame"));

    setsolidsurf(solidsurf);

//        Opacity

    if (!LBLopacity) {
        LBLopacity = new QLabel();
        LBLopacity->setText(tr("Opacity:"));
    }

    if (!LBLalpha)
        LBLalpha = new QLabel();

    if (!SLDopacity) {
        SLDopacity = new QSlider(Qt::Horizontal);

        SLDopacity->setRange(0, 100);
        SLDopacity->setSingleStep(1);
        SLDopacity->setPageStep(10);
        SLDopacity->setTickPosition(QSlider::TicksBelow);

        connect(SLDopacity, &QSlider::valueChanged,
                this, &isosurface::SLDopacity_changed);

        connect(SLDopacity, &QSlider::sliderReleased,
                this, &isosurface::SLDopacity_released);
    }

    setopacity(opacity);

//        Translucency correction
    if (!CHKtranslucence) {
        CHKtranslucence = new QCheckBox(tr("Translucence correction"));
        CHKtranslucence->setChecked(gettranslucence());

        connect(CHKtranslucence, &QCheckBox::toggled,
                this, &isosurface::CHKtranslucence_changed);
    }

//        Normals computed from interpolated gradient
    if (!CHKnormalgrad)
        CHKnormalgrad = new QCheckBox(tr("Compute normals from interpolated gradient"));
    CHKnormalgrad->setChecked(normalgrad);
    CHKnormalgrad->setVisible(compatderiv);
    connect(CHKnormalgrad, &QCheckBox::toggled,
            this, &isosurface::CHKnormalgrad_changed);

    //        Show grid
    if (!CHKshowgrid) {
        CHKshowgrid = new QCheckBox(tr("Show grid boundaries"));
        CHKshowgrid->setChecked(showgridbound);

        connect(CHKshowgrid, &QCheckBox::toggled,
                this, &isosurface::CHKshowgrid_changed);
    }

    if (!FRMhighquality)
        FRMhighquality = new QGroupBox(tr("High quality surface"));

    // Save current isosurface
    if (!BTNsave) {
        BTNsave = new QPushButton(tr("Save current isosurface"));
        BTNsave->setToolTip(tr("Saves the current isosurface geometry "
                               "to a file without recalculating it"));

        connect(BTNsave, &QPushButton::clicked,
                this, &isosurface::BTNsave_clicked);
    }

    FRMhighquality->setToolTip(tr("Computes the isosurface with analytical gradient and stores it in a file to be loaded with the Add surface option"));
    FRMhighquality->setStyleSheet("QGroupBox::title{padding 2 2000}");

    if (!LBLfilename)
        LBLfilename = new QLabel(tr("File: "),FRMhighquality);

    if (!TXTisosurffilename)
        TXTisosurffilename = new QLineEdit(FRMhighquality);
    TXTisosurffilename->setText(basename);

    if (!CHKmpi)
        CHKmpi = new QCheckBox(tr("MPI"),FRMhighquality);

    if (!LBLmpi)
        LBLmpi = new QLabel(tr("Number of processors"),FRMhighquality);

    if (!SPBmpi)
        SPBmpi = new QSpinBox(FRMhighquality);
    SPBmpi->setRange(1, maxnumprocessors);
    SPBmpi->setValue(nprocessors);
    SPBmpi->setMaximumWidth(60);
    SPBmpi->setToolTip(tr("Number of processors"));
    if (mpi){
        CHKmpi->setChecked(true);
        SPBmpi->setEnabled(true);
    }
    else{
        CHKmpi->setHidden(true);
        CHKmpi->setChecked(false);
        SPBmpi->setHidden(true);
        SPBmpi->setEnabled(false);
    }
    connect(CHKmpi, SIGNAL(stateChanged(int)), this, SLOT(CHKmpi_changed(int)));
    connect(SPBmpi, SIGNAL(valueChanged(int)), this, SLOT(SPBmpi_changed(int)));

    if (!BTNexec)
        BTNexec = new QPushButton(QIcon(":/images/exec.png"), tr("Exec"),FRMhighquality);
    connect(BTNexec, SIGNAL(clicked()), this, SLOT(BTNexec_clicked()));

    if (!BTNstop)
        BTNstop = new QPushButton(QIcon(":/images/stop.png"), tr("Stop"),FRMhighquality);
    BTNstop->setEnabled(myProcess && myProcess->state() != QProcess::NotRunning);
    connect(BTNstop, SIGNAL(clicked()), this, SLOT(processStop()));

    if (!LBLstatus)
        LBLstatus = new QLabel(tr(""),FRMhighquality);

//        Layouts

    QHBoxLayout *layout1 = new QHBoxLayout();
    layout1->addStretch();
    layout1->addWidget(LBLcontourvalue);
    layout1->addWidget(TXTcontourvalue);
    layout1->addStretch();

    QHBoxLayout *layout2 = new QHBoxLayout();
    layout2->addStretch();
    layout2->addWidget(LBLscale);
    layout2->addWidget(RBTscalelog);
    layout2->addWidget(RBTscalelin);
    layout2->addStretch();

    QHBoxLayout *layout3 = new QHBoxLayout();
    layout3->addStretch();
    layout3->addWidget(LBLsensitive);
    layout3->addWidget(SPBsensitive);
    layout3->addStretch();

    QVBoxLayout *layout4 = new QVBoxLayout();
    layout4->addStretch();
    layout4->addLayout(layout1);
    layout4->addWidget(SLDcontourvalue);
    layout4->addWidget(CHKbothsigns, 0, Qt::AlignHCenter);
    layout4->addLayout(layout2);
    layout4->addLayout(layout3);
    layout4->addStretch();

    QHBoxLayout *layout5 = new QHBoxLayout();
    layout5->addStretch();
    layout5->addWidget(BTNsurfcolor);
    layout5->addStretch();

    QHBoxLayout *layout6 = new QHBoxLayout(FRMsurftype);
    layout6->addStretch();
    layout6->addWidget(RBTsolidsurf);
    layout6->addWidget(RBTwiresurf);
    layout6->addStretch();

    QHBoxLayout *layout7 = new QHBoxLayout();
    layout7->addWidget(LBLopacity,0,Qt::AlignLeft);
    layout7->addWidget(LBLalpha,0,Qt::AlignRight);

    QVBoxLayout *layout8 = new QVBoxLayout();
    layout8->addLayout(layout7);
    layout8->addWidget(SLDopacity);
    layout8->addStretch();

    QHBoxLayout *layout9 = new QHBoxLayout();
    layout9->addStretch();
    layout9->addWidget(CHKtranslucence);
    layout9->addStretch();

    QVBoxLayout *layout10 = new QVBoxLayout(FRMsurfcolor);
    layout10->addLayout(layout5);
    layout10->addWidget(FRMsurftype);
    layout10->addLayout(layout8);
    layout10->addLayout(layout9);

    QHBoxLayout *Layout11 = new QHBoxLayout();
    Layout11->addWidget(LBLfilename);
    Layout11->addWidget(TXTisosurffilename);

    QHBoxLayout *Layout12 = new QHBoxLayout();
    Layout12->addWidget(CHKmpi);
    Layout12->addWidget(LBLmpi);
    Layout12->addWidget(SPBmpi);

    QHBoxLayout *Layout13 = new QHBoxLayout();
    Layout13->addStretch();
    Layout13->addWidget(BTNstop,0,Qt::AlignRight);
    Layout13->addWidget(BTNexec,0,Qt::AlignRight);

    QHBoxLayout *Layout14 = new QHBoxLayout();
    Layout14->addWidget(LBLstatus,0,Qt::AlignLeft);
    Layout13->addStretch();

    QVBoxLayout *Layout15 = new QVBoxLayout(FRMhighquality);
    Layout15->addLayout(Layout11);
    Layout15->addLayout(Layout12);
    Layout15->addLayout(Layout13);
    Layout15->addLayout(Layout14);

    QVBoxLayout *layout = new QVBoxLayout(FRMisosurface);
    layout->addStretch();
    layout->addLayout(layout4);
    layout->addWidget(FRMsurfcolor);
    layout->addWidget(CHKnormalgrad);
    layout->addWidget(CHKshowgrid);
    layout->addWidget(BTNsave, 0, Qt::AlignHCenter);
    layout->addWidget(FRMhighquality);
    layout->addStretch();

    editoropen = true;
    return FRMisosurface;
}

void isosurface::closeeditor(){
    if (!editoropen){
        return;
    }
    delete LBLstatus;
    LBLstatus = nullptr;
    delete LBLfilename;
    LBLfilename = nullptr;
    delete TXTisosurffilename;
    TXTisosurffilename = nullptr;
    delete SPBmpi;
    SPBmpi = nullptr;
    delete LBLmpi;
    LBLmpi = nullptr;
    delete CHKmpi;
    CHKmpi = nullptr;
    delete BTNexec;
    BTNexec = nullptr;
    delete BTNsave;
    BTNsave = nullptr;
    delete BTNstop;
    BTNstop = nullptr;
    delete BTNsurfcolor;
    BTNsurfcolor = nullptr;
    delete CHKbothsigns;
    CHKbothsigns = nullptr;
    delete CHKnormalgrad;
    CHKnormalgrad = nullptr;
    delete CHKshowgrid;
    CHKshowgrid = nullptr;
    delete CHKtranslucence;
    CHKtranslucence = nullptr;
    delete LBLalpha;
    LBLalpha = nullptr;
    delete LBLcontourvalue;
    LBLcontourvalue = nullptr;
    delete LBLopacity;
    LBLopacity = nullptr;
    delete LBLscale;
    LBLscale = nullptr;
    delete LBLsensitive;
    LBLsensitive = nullptr;
    delete myDoubleValidator;
    myDoubleValidator = nullptr;
    delete RBTscalelin;
    RBTscalelin = nullptr;
    delete RBTscalelog;
    RBTscalelog = nullptr;
    delete RBTsolidsurf;
    RBTsolidsurf = nullptr;
    delete RBTwiresurf;
    RBTwiresurf = nullptr;
    delete SLDcontourvalue;
    SLDcontourvalue = nullptr;
    delete SLDopacity;
    SLDopacity = nullptr;
    delete SPBsensitive;
    SPBsensitive = nullptr;
    delete TXTcontourvalue;
    TXTcontourvalue = nullptr;
    delete FRMhighquality;
    FRMhighquality = nullptr;
    delete FRMsurftype;
    FRMsurftype = nullptr;
    delete FRMsurfcolor;
    FRMsurfcolor = nullptr;
    delete FRMisosurface;
    FRMisosurface = nullptr;

    editoropen = false;
}

//  ------------------------------------------------------------------------------------------------------------------
//
//          Functions and slots for surface editor
//
//  ------------------------------------------------------------------------------------------------------------------

// Function getscalevalueInt
//    Returns slider position ix corresponding to function value fx.
//      i0, i1: range of slider scale
//      f0, f1: function values at i0 and i1
//      logs: if true: logatihmic scale, if false: linear scale
int isosurface::getscalevalueInt(float fx,
                                 int i0, int i1,
                                 float f0, float f1,
                                 bool logs)
{
    // Handle degenerate intervals

    if (i1 <= i0 || f1 <= f0)
        return i0;

    // Ensure exact correspondence at the endpoints

    if (fx <= f0)
        return i0;

    if (fx >= f1)
        return i1;

    if (!std::isfinite(fx))
        return i0;

    // Use double precision for intermediate calculations

    const double span = double(f1) - double(f0);
    const double offset = double(fx) - double(f0);

    double fraction;

    if (logs) {

        const double dlt = std::pow(10.0, -logdlt);

        fraction = std::log1p(offset / dlt)
                   / std::log1p(span / dlt);

    } else {

        fraction = offset / span;
    }

    const double position = i0 + fraction * (i1 - i0);

    const int ix = logs
                       ? static_cast<int>(std::round(position))
                       : static_cast<int>(position);

    return qBound(i0, ix, i1);
}

// Function getscalevalueFloat
//    Returns function value fx corresponding to slider position ix.
//      i0, i1: range of slider scale
//      f0, f1: function values at i0 and i1
//      logs: if true: logatihmic scale, if false: linear scale
float isosurface::getscalevalueFloat(int ix,
                                     int i0, int i1,
                                     float f0, float f1,
                                     bool logs)
{
    // Handle degenerate intervals

    if (i1 <= i0 || f1 <= f0)
        return f0;

    // Ensure exact correspondence at the endpoints

    if (ix <= i0)
        return f0;

    if (ix >= i1)
        return f1;

    // Use double precision for intermediate calculations

    const double span = double(f1) - double(f0);

    const double fraction =
        double(ix - i0) / double(i1 - i0);

    double fx;

    if (logs) {

        const double dlt = std::pow(10.0, -logdlt);

        fx = double(f0)
             + dlt * std::expm1(
                   fraction * std::log1p(span / dlt)
                   );

    } else {

        fx = double(f0) + fraction * span;
    }

    return qBound(f0, static_cast<float>(fx), f1);
}

void isosurface::toggleshowsurf()
{
    setvisible(!isvisible());

    if (isvisible() && !hasGeneratedGeometry())
        requestSurfaceGeneration();

    emit updatedisplay();
}

void isosurface::BTNexec_clicked(){

    if (bothsigns) {
        QMessageBox::information(
            this,
            tr("High quality isosurface"),
            tr("High quality generation in both-sign mode "
               "is not yet supported. "
               "Please switch to single-sign mode.")
            );
        return;
    }

    QString path = QFileInfo(fullname).path();
    QString suffix = QFileInfo(name).suffix();

    if (!QFile::exists(QString(path+"/"+ProjectName+"_2016.damqt"))){
        QMessageBox msgBox;
        msgBox.setText(tr("High quality isosurface"));
        msgBox.setInformativeText(tr("File %1 does not exist. Cannot do operation. ").arg(path+"/"+ProjectName+"_2016.damqt"));
        msgBox.setIcon(QMessageBox::Warning);
        msgBox.exec();
        return;
    }
    if (!isdensity){
        if (!QFile::exists(QString(path+"/"+ProjectName+"_2016.dmqtv"))){
            QMessageBox msgBox;
            msgBox.setText(tr("High quality isosurface"));
            msgBox.setInformativeText(tr("File %1 does not exist. Cannot do operation. ").arg(path+"/"+ProjectName+"_2016.dmqtv"));
            msgBox.setIcon(QMessageBox::Warning);
            msgBox.exec();
            return;
        }
    }
    QString stdinput;
    if (isdensity){
        stdinput = path+"/"+basename+"-DAMISODEN_400.inp";
    }
    else{
        stdinput = path+"/"+basename+"-DAMISOPOT_400.inp";
    }

    QFile inputfile(stdinput);
    if (!inputfile.isOpen()){
        inputfile.open(QFile::Text | QFile::WriteOnly);
    }
    QTextStream infile(&inputfile);
    infile << "&OPTIONS\n";
    infile << " lmaxrep = 15\n";
    infile << " contourval = " << QString("%1").arg(contourvalue) << " \n";
    if (isdensity){
        infile << " gridname = \"" << basename+"-d.plt" << "\" \n";
        infile << " filename = \"" << TXTisosurffilename->text()+"-d" << "\" \n";
    }
    else{
        infile << " gridname = \"" << basename+"-v.plt" << "\" \n";
        infile << " filename = \"" << TXTisosurffilename->text()+"-v" << "\" \n";
    }
    if (iswindows){
        infile << " iswindows = T\n";
    }
    else{
        infile << " iswindows = F\n";
    }
    infile << " lbinary = T\n";
    infile << "&END\n";
    infile << "\""+path+"/"+ProjectName+"\"";
    inputfile.close();
    QString stdoutput;
    QString strprocess;
    if (isdensity){
        if (mpi && CHKmpi->isChecked()){
            processname = "DAMISODEN_400_mpi.exe";
            QString execName = get_execName(processname, QString("DAM_400_mpi"));
            if (execName.isEmpty())
                return;
            if (iswindows) {
                // Windows + Cygwin – wrapper script in the same directory as the GUI executable
                QString wrapperScript = QDir(QCoreApplication::applicationDirPath()).filePath("run_mpi.sh");
                strprocess = QString("bash \"%1\" %2 \"%3\" \"%4\"")
                .arg(wrapperScript)
                .arg(SPBmpi->value())
                .arg(execName)
                .arg(stdinput);
            } else {
                // Linux/macOS – use native mpirun
                strprocess = QString("%1 -np %2 %3 %4")
                .arg(mpicommand)
                .arg(SPBmpi->value())
                .arg(mpiflags)
                .arg(execName);
            }
            stdoutput = path+"/"+basename+"-DAMISODEN_400_mpi.out";
        }
        else{
            processname = "DAMISODEN_400.exe";
            QString execName = get_execName(processname, QString("DAM_400"));
            strprocess = execName;
            stdoutput = path+"/"+basename+"-DAMISODEN_400.out";
//            qDebug() << "strprocess = " << strprocess;
        }
    }
    else{
        if (mpi && CHKmpi->isChecked()){
            processname = "DAMISOPOT_400_mpi.exe";
            QString execName = get_execName(processname, QString("DAM_400_mpi"));
            // strprocess = QString("%1 %2 %3 %4 %5").arg(mpicommand).arg("-np")
            //             .arg(SPBmpi->value()).arg(mpiflags).arg(execName);
            // stdoutput = path+"/"+basename+"-DAMISOPOT_400_mpi.out";
            if (iswindows) {
                // Windows + Cygwin – wrapper script in the same directory as the GUI executable
                QString wrapperScript = QDir(QCoreApplication::applicationDirPath()).filePath("run_mpi.sh");
                strprocess = QString("bash \"%1\" %2 \"%3\" \"%4\"")
                .arg(wrapperScript)
                .arg(SPBmpi->value())
                .arg(execName)
                .arg(stdinput);
            } else {
                // Linux/macOS – use native mpirun
                strprocess = QString("%1 -np %2 %3 %4")
                .arg(mpicommand)
                .arg(SPBmpi->value())
                .arg(mpiflags)
                .arg(execName);
            }
            stdoutput = path+"/"+basename+"-DAMISOPOT_400_mpi.out";
        }
        else{
            stdoutput = path+"/"+basename+"-DAMISOPOT_400.out";
            processname = "DAMISOPOT_400.exe";
            QString execName = get_execName(processname, QString("DAM_400"));
            strprocess = execName;
        }
    }
    if (myProcess){
        delete myProcess;
        myProcess = nullptr;
    }
    myProcess = new QProcess(this);
    myProcess->setStandardInputFile(stdinput);
    myProcess->setStandardOutputFile(stdoutput,QIODevice::Truncate);
    myProcess->setStandardErrorFile(stdoutput,QIODevice::Append);
    connect(myProcess, SIGNAL(started()), this, SLOT(processStart()));
    connect(myProcess, SIGNAL(error(QProcess::ProcessError)), this, SLOT(processError(QProcess::ProcessError)));
    connect(myProcess, SIGNAL(finished(int, QProcess::ExitStatus)), this, SLOT(processOutput(int, QProcess::ExitStatus)));
    myProcess->start(strprocess);
    return;
}

void isosurface::BTNsave_clicked()
{
    if (bothsigns) {
        QMessageBox::information(
            this,
            tr("Save current isosurface"),
            tr("Saving both-sign isosurfaces is not yet supported. "
               "Please switch to single-sign mode.")
            );
        return;
    }

    if (allvertices.isEmpty() || allindices.isEmpty()) {
        QMessageBox::warning(
            this,
            tr("Save current isosurface"),
            tr("There is no isosurface geometry to save.")
            );
        return;
    }

    const QString extension = isdensity
                                  ? QStringLiteral(".isoden")
                                  : QStringLiteral(".isopot");

    const QString filter = isdensity
                               ? tr("Density isosurfaces (*.isoden)")
                               : tr("Potential isosurfaces (*.isopot)");

    // Include the signed contour value in the suggested filename
    QString contour = QString::number(
        contourvalue, 'g', std::numeric_limits<float>::max_digits10
        );

    if (contourvalue > 0.0f)
        contour.prepend('+');

    const QString suggestedName =
        name + "_" + contour + extension;

    const QString path = QFileInfo(fullname).absolutePath();

    QString filename = QFileDialog::getSaveFileName(
        this,
        tr("Save current isosurface"),
        QDir(path).filePath(suggestedName),
        filter
        );

    if (filename.isEmpty())
        return;

    if (!filename.endsWith(extension, Qt::CaseInsensitive)) {
        QMessageBox::warning(
            this,
            tr("Save current isosurface"),
            tr("The filename must have the %1 extension.")
                .arg(extension)
            );
        return;
    }

    if (!saveToFile(filename)) {
        QMessageBox::warning(
            this,
            tr("Save current isosurface"),
            tr("Unable to save the isosurface to file:\n%1")
                .arg(filename)
            );
    }
}

void isosurface::BTNsurfcolor_clicked()
{
    QColor newcolor = QColorDialog::getColor(surfcolor, this);

    if (!newcolor.isValid())
        return;

    setsurfcolor(newcolor);
    BTNsurfcolor->setColor(&newcolor);

    const int r = newcolor.red();
    const int g = newcolor.green();
    const int b = newcolor.blue();

    QString lblstring;

    if ((r > 210 || b > 0) && g > 210) {
        lblstring = QString(
                        "QPushButton { color : rgb(0, 0, 0); "
                        "background-color : rgb(%1,%2,%3); }"
                        ).arg(r).arg(g).arg(b);
    } else {
        lblstring = QString(
                        "QPushButton { color : rgb(255, 255, 255); "
                        "background-color : rgb(%1,%2,%3); }"
                        ).arg(r).arg(g).arg(b);
    }

    // Generate geometry only if it has never been generated successfully

    if (!hasGeneratedGeometry())
        requestSurfaceGeneration();

    emit updatelabelcolor(lblstring);
    emit updatedisplay();
}

void isosurface::CHKbothsigns_changed(bool checked)
{
    if (bothsigns == checked)
        return;

    // Preserve the previous state

    const bool previousBothSigns = bothsigns;
    const bool previousSingleSignNegative = singleSignNegative;
    const float previousContour = contourvalue;

    if (checked) {
        // Preserve the sign selected in single-sign mode
        singleSignNegative = contourvalue < 0.0f;
        contourvalue = qAbs(contourvalue);
    } else {
        // Restore the sign selected before enabling both signs
        contourvalue = singleSignNegative
                           ? -qAbs(contourvalue)
                           :  qAbs(contourvalue);
    }

    setBothSigns(checked);

    // Ensure that the contour value belongs to the new range

    contourvalue = qBound(
        contourRangeMin(),
        contourvalue,
        contourRangeMax()
        );

    updateContourControls();

    if (!requestSurfaceGeneration()) {

        // Restore the previous state

        setBothSigns(previousBothSigns);
        singleSignNegative = previousSingleSignNegative;
        contourvalue = previousContour;

        const QSignalBlocker blocker(CHKbothsigns);
        CHKbothsigns->setChecked(previousBothSigns);

        updateContourControls();

        return;
    }

    emit updatedisplay();
}

void isosurface::CHKnormalgrad_changed()
{
    const bool previousNormalGrad = normalgrad;

    setnormalgrad(CHKnormalgrad->isChecked());

    if (normalgrad == previousNormalGrad)
        return;

    if (!requestSurfaceGeneration()) {

        // Restore the previous normal calculation method

        setnormalgrad(previousNormalGrad);

        return;
    }

    emit updatedisplay();
}

void isosurface::CHKshowgrid_changed(){
    setshowgridbound(CHKshowgrid->isChecked());

    emit updatedisplay();
}

void isosurface::CHKmpi_changed(int state)
{
    if (CHKmpi->isChecked()){
        LBLmpi->setEnabled(true);
        SPBmpi->setEnabled(true);
    }
    else{
        LBLmpi->setEnabled(false);
        SPBmpi->setEnabled(false);
    }
}

void isosurface::CHKtranslucence_changed()
{
    const bool checked = CHKtranslucence->isChecked();

    if (gettranslucence() == checked)
        return;

    settranslucence(checked);
    emit updatedisplay();
}

bool isosurface::requestSurfaceGeneration()
{
    bool success = false;

    emit generatesurface(success);

    return success;
}

void isosurface::commitContourValue(float contour)
{
    qDebug() << "CONTOUR COMMIT"
             << this
             << "previous =" << contourvalue
             << "requested =" << contour;

    if (contourvalue == contour) {
        qDebug() << "CONTOUR UNCHANGED";
        return;
    }

    const float previousContour = contourvalue;

    contourvalue = contour;

    if (!requestSurfaceGeneration()) {

        qDebug() << "CONTOUR GENERATION FAILED"
                 << "restoring =" << previousContour;

        contourvalue = previousContour;
        updateContourControls();
        return;
    }

    qDebug() << "CONTOUR GENERATION SUCCESS"
             << "contour =" << contourvalue;

    emit updatedisplay();
}

void isosurface::emitupdateRightMenu(){
    emit updateRightMenu();
}

QString isosurface::get_execName(QString processname, QString subdir){
#if defined(Q_WS_WIN) || defined(Q_OS_WIN)
    QString execName = processname;
    if (!QFileInfo::exists(execName)){
        execName = QCoreApplication::applicationDirPath()+"/"+processname;
    }
#else
    QString execName = QCoreApplication::applicationDirPath()+"/"+processname;
    if (!QFileInfo::exists(execName)){
        execName = processname;
    }
#endif
    if (!QFileInfo::exists(execName))
        execName = QCoreApplication::applicationDirPath()+"/../"+subdir+"/"+processname;
    if (!QFileInfo::exists(execName)){
        QString message1, message2, message3;
        QString direc = QString(QCoreApplication::applicationDirPath());
        direc.truncate(direc.lastIndexOf(QChar('/')));
        message1 = QString(tr("Executable file %1 does not exist\n\n").arg(processname));
        message2 = QString(tr("Check that the program is installed in any of the following directories: \n\n %1 \n %2 \n\n")
                        .arg(QCoreApplication::applicationDirPath()+"/")
                        .arg(direc+"/"+subdir+"/"));
        message3 = QString(tr("or in any other directory available in your $PATH"));
        int messagelen = qMax(qMax(message1.length(),message2.length()),message3.length());
        QMessageBox msg;
        msg.setText(message1+message2+message3);
        msg.setIcon(QMessageBox::Critical);
        QSpacerItem* horizontalSpacer = new QSpacerItem(messagelen * 4, 0, QSizePolicy::Minimum, QSizePolicy::Expanding);
        QGridLayout* layout = (QGridLayout*)msg.layout();
        layout->addItem(horizontalSpacer, layout->rowCount(), 0, 1, layout->columnCount());
        msg.exec();
        return QString("");
    }
    return execName;
}


//    Starts an external process
void isosurface::processStart()
{
    BTNexec->setEnabled(false);
    BTNstop->setEnabled(true);
    LBLstatus->setText(tr("Computing..."));
}

//    Stops the external process currently running
void isosurface::processStop()
{
    if (!myProcess || myProcess->state() == QProcess::NotRunning)
        return;

    #if defined(Q_WS_WIN) || defined(Q_OS_WIN) || QT_VERSION < 0x050000
        myProcess->kill();
    #else
        if (myProcess->arguments().count() > 2){
            QString procname = myProcess->arguments().at(2);
            if (procname.contains("_mpi")){      // In case of mpi runs, kill all associated processes
                procname = procname.split('.').first();
                QProcess getprocesses;
                QString pgrep;
                pgrep = QString("pgrep -f %1").arg(procname);
                getprocesses.start(pgrep);
                getprocesses.waitForFinished();
                QByteArray procnumbers = getprocesses.readAllStandardOutput();
                QString procstring(procnumbers);
                QStringList procslist = procstring.split("\n");
                QMessageBox msgBox;
                msgBox.setInformativeText(QString(tr("Do you want to kill all processes named %1?").arg(procname)+"\n"
                       + tr("The following processes will be killed: "))+procstring.replace("\n"," "));
                msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No | QMessageBox:: Cancel);
                msgBox.setDefaultButton(QMessageBox::Cancel);
                msgBox.setButtonText(QMessageBox::Yes, tr("Yes"));
                msgBox.setButtonText(QMessageBox::No, tr("No"));
                msgBox.setButtonText(QMessageBox::Cancel, tr("Cancel"));
                msgBox.setIcon(QMessageBox::Warning);
                int ret = msgBox.exec();
                if (ret == QMessageBox::Yes){
                    for (int i = 1; i < procslist.length()-1 ; i++){  // Kill the processes one by one (the last element in procslist is empty)
                        QProcess killprocess;
                        QString strprocess;
                        strprocess = QString("kill -9 %1").arg(procslist.at(i));
                        killprocess.start(strprocess);
                        killprocess.waitForFinished();
                    }
                }
                myProcess->kill();
            }
        }
        else{
            myProcess->kill();
        }
    #endif
    BTNexec->setEnabled(true);
    LBLstatus->setText(tr("Process stopped"));
}


//    Returns the error code of the external process currently running
void isosurface::processError(QProcess::ProcessError error)
{
    if(error==QProcess::FailedToStart){
        QString message;
        message = QString("Error %1").arg(error)
                + QString(tr("Process failed to start program %1\n").arg(processname))
                + QString(tr("Check that the program is installed in the directory: \n %1 \n")
                              .arg(QCoreApplication::applicationDirPath()))
                + QString(tr("or in any other directory in your $PATH"));
        QMessageBox::critical(this,QString("Error %1").arg(error),message);
    }
    else{
        QMessageBox::critical(this,QString("Error %1").arg(error),tr("Error when running program %1").arg(processname));
    }
    BTNexec->setEnabled(true);
    BTNstop->setEnabled(false);
    LBLstatus->setText(tr("Process failed"));
}

//    Slot to be run when a process ends
void isosurface::processOutput(int exitCode, QProcess::ExitStatus exitStatus){
    if(!(exitStatus==QProcess::NormalExit)){
        QMessageBox::information(this,QString(tr("High quality isosurface")),
                    QString(tr("Process %1 crashed, exit code = %2")).arg(processname).arg(exitCode));
    }
    else{
        LBLstatus->setText(tr("Calculation finished"));
    }
    BTNexec->setEnabled(true);
    BTNstop->setEnabled(false);
}

void isosurface::RBTscale_changed()
{

    qDebug() << "CONTOUR SCALE CHANGED"
             << this
             << "previous =" << logarithmicScale
             << "requested =" << RBTscalelog->isChecked();

    logarithmicScale = RBTscalelog->isChecked();

    updateContourControls();

    LBLsensitive->setVisible(logarithmicScale);
    SPBsensitive->setVisible(logarithmicScale);
}

void isosurface::RBTsurftype_changed()
{
    const bool checked = RBTsolidsurf->isChecked();

    if (solidsurf == checked)
        return;

    setsolidsurf(checked);

    emit updatedisplay();
}

void isosurface::SLDcontourvalue_changed(int ix)
{

    qDebug() << "CONTOUR SLIDER CHANGED"
             << this
             << "position =" << ix
             << "sliderDown =" << SLDcontourvalue->isSliderDown()
             << "stored =" << contourvalue;

    const float contour = getscalevalueFloat(
        ix,
        SLDcontourvalue->minimum(),
        SLDcontourvalue->maximum(),
        contourRangeMin(),
        contourRangeMax(),
        logarithmicScale
        );

    TXTcontourvalue->setText(
        QString::number(contour, 'g',
                        std::numeric_limits<float>::max_digits10)
        );

    // During dragging, only preview the contour value

    if (SLDcontourvalue->isSliderDown())
        return;

    // Commit changes made without dragging

    commitContourValue(contour);
}

void isosurface::SLDcontourvalue_pressed()
{

    qDebug() << "CONTOUR SLIDER PRESSED"
             << this
             << "position =" << SLDcontourvalue->sliderPosition();

    contourSliderStartPosition =
        SLDcontourvalue->sliderPosition();
}

void isosurface::SLDcontourvalue_released()
{

    qDebug() << "CONTOUR SLIDER RELEASED"
             << this
             << "position =" << SLDcontourvalue->sliderPosition()
             << "start =" << contourSliderStartPosition;

    const int ix = SLDcontourvalue->sliderPosition();

    // Preserve the original contour if the slider has not moved

    if (ix == contourSliderStartPosition) {

        updateContourControls();
        return;
    }

    const float contour = getscalevalueFloat(
        ix,
        SLDcontourvalue->minimum(),
        SLDcontourvalue->maximum(),
        contourRangeMin(),
        contourRangeMax(),
        logarithmicScale
        );

    TXTcontourvalue->setText(
        QString::number(contour, 'g',
                        std::numeric_limits<float>::max_digits10)
        );

    commitContourValue(contour);
}

void isosurface::SLDopacity_changed(int ix)
{
    LBLalpha->setNum(ix);

    if (SLDopacity->isSliderDown())
        return;

    SLDopacity_released();
}

void isosurface::SLDopacity_released()
{
    const float newOpacity = SLDopacity->value() / 100.0f;

    if (opacity == newOpacity && hasGeneratedGeometry())
        return;

    setopacity(newOpacity);

    // Generate geometry only if it has never been generated successfully

    if (!hasGeneratedGeometry())
        requestSurfaceGeneration();

    emit updatedisplay();
}

void isosurface::SPBmpi_changed(int nprocessors)
{
    SPBmpi->setValue(nprocessors);
//    qDebug() << "SPBmpi->value() = " << SPBmpi->value();
}

void isosurface::SPBsensitive_changed(int value)
{

    qDebug() << "CONTOUR SENSITIVITY CHANGED"
             << this
             << "previous =" << logdlt
             << "requested =" << value;

    logdlt = value;

    updateContourControls();
}

void isosurface::TXTcontourvalue_changed()
{
    bool ok = false;

    const float contour =
        TXTcontourvalue->text().toFloat(&ok);

    qDebug() << "CONTOUR TEXT CHANGED"
             << this
             << "text =" << TXTcontourvalue->text()
             << "parsed =" << contour
             << "ok =" << ok
             << "previous =" << contourvalue
             << "min =" << contourRangeMin()
             << "max =" << contourRangeMax();

    if (!ok ||
        !std::isfinite(contour) ||
        contour < contourRangeMin() ||
        contour > contourRangeMax()) {

        qDebug() << "CONTOUR TEXT REJECTED";

        updateContourControls();
        return;
    }

    commitContourValue(contour);

    updateContourControls();
}

void isosurface::updateContourControls()
{
    // The editor controls may not have been created yet.
    if (!TXTcontourvalue || !SLDcontourvalue || !myDoubleValidator)
        return;

    qDebug() << "CONTOUR CONTROLS UPDATE"
             << this
             << "text =" << TXTcontourvalue->text()
             << "stored =" << contourvalue
             << "logarithmic =" << logarithmicScale
             << "sensitivity =" << logdlt;

    const QSignalBlocker sliderBlocker(SLDcontourvalue);
    const QSignalBlocker textBlocker(TXTcontourvalue);

    myDoubleValidator->setRange(
        contourRangeMin(),
        contourRangeMax(),
        -1
        );

    const int ix = getscalevalueInt(
        contourvalue,
        SLDcontourvalue->minimum(),
        SLDcontourvalue->maximum(),
        contourRangeMin(),
        contourRangeMax(),
        logarithmicScale
        );

    SLDcontourvalue->setSliderPosition(ix);

    TXTcontourvalue->setText(
        QString::number(contourvalue, 'g',
                        std::numeric_limits<float>::max_digits10)
        );
}

//  ------------------------------------------------------------------------------------------------------------------
//
//      General purpose functions
//
//  ------------------------------------------------------------------------------------------------------------------

void isosurface::generategridbounds(const float *a){
//    float xmin, xmax, ymin, ymax, zmin, zmax;
    const float xmin = a[0];
    const float xmax = a[1];
    const float ymin = a[2];
    const float ymax = a[3];
    const float zmin = a[4];
    const float zmax = a[5];

    griddimensions = {xmin, xmax, ymin, ymax, zmin, zmax};

    gridvertices.clear();
    QVector4D color = QVector4D(1.,0.5,0.,1.);
    VertexNormalData v;
    v.normal.setX(0.);
    v.normal.setY(0.);
    v.normal.setZ(1.);
    v.color.setX(color.x());
    v.color.setY(color.y());
    v.color.setZ(color.z());
    v.color.setW(color.w());
    v.position.setX(xmin);
    v.position.setY(ymin);
    v.position.setZ(zmin);
    gridvertices.append(v);
    v.position.setX(xmax);
    v.position.setY(ymin);
    v.position.setZ(zmin);
    gridvertices.append(v);
    v.position.setX(xmax);
    v.position.setY(ymax);
    v.position.setZ(zmin);
    gridvertices.append(v);
    v.position.setX(xmin);
    v.position.setY(ymax);
    v.position.setZ(zmin);
    gridvertices.append(v);
    v.position.setX(xmin);
    v.position.setY(ymin);
    v.position.setZ(zmax);
    gridvertices.append(v);
    v.position.setX(xmax);
    v.position.setY(ymin);
    v.position.setZ(zmax);
    gridvertices.append(v);
    v.position.setX(xmax);
    v.position.setY(ymax);
    v.position.setZ(zmax);
    gridvertices.append(v);
    v.position.setX(xmin);
    v.position.setY(ymax);
    v.position.setZ(zmax);
    gridvertices.append(v);
    gridindicesoffset.clear();
    gridindices.clear();
    gridindicesoffset << 0 << 2 << 4 << 6 << 8 << 10 << 12 << 14 << 16 << 18 << 20 << 22 << 24;
    gridindices << 0 << 1 << 1 << 2 << 2 << 3 << 3 << 0 << 4 << 5 << 5 << 6 << 6 << 7 << 7 << 4
                << 0 << 4 << 1 << 5 << 2 << 6 << 3 << 7;
}

QString isosurface::get_basename(){
    QString base = name;
    int i = base.indexOf("-d_surf");
    isdensity = (i >= 0);
    if (i < 0){
        i = base.indexOf("-v_surf");
        if (i < 0){
            QMessageBox msgBox;
            msgBox.setText(tr("High quality isosurface"));
            msgBox.setInformativeText(tr("Extension of file %1 must be -d_surf* or -v_surf*. Cannot do operation.").arg(base));
            msgBox.setIcon(QMessageBox::Warning);
            msgBox.exec();
            return name;
        }
    }
    base.truncate(i);
    return base;
}

QPoint isosurface::getinitialposition(){
    return initialposition;
}

bool isosurface::getnormalgrad(){
    return normalgrad;
}

bool isosurface::getshowgridbound(){
    return showgridbound;
}

bool isosurface::getsolidsurf(){
    return solidsurf;
}

bool isosurface::gettranslucence(){
    return translucence;
}

bool isosurface::hasGeneratedGeometry() const
{
    return geometryGenerated;
}

bool isosurface::isvisible(){
    return visible;
}

float isosurface::getcontourvalue(){
    return contourvalue;
}

float isosurface::getmaxcontourvalue(){
    return maxcontourvalue;
}

float isosurface::getmincontourvalue(){
    return mincontourvalue;
}

float isosurface::getopacity(){
    return opacity;
}

QColor isosurface::getsurfcolor(){
    return surfcolor;
}

QString isosurface::getfullname(){
    return fullname;
}

QString isosurface::getname(){
    return name;
}


QVector <GLuint> isosurface::getallindices(){
    return allindices;
}

QVector <VertexNormalData> isosurface::getallvertices(){
    return allvertices;
}

bool isosurface::saveToFile(const QString &filename) const
{
    static_assert(sizeof(float) == 4,
                  "Isosurface file format requires 32-bit floats");

    // Check grid metadata
    if (gridnxyz.size() != 3 || griddimensions.size() != 6)
        return false;

    for (int n : gridnxyz) {
        if (n < 2)
            return false;
    }

    // Check mesh dimensions
    if (allvertices.isEmpty() || allindices.isEmpty())
        return false;

    if (allindices.size() % 3 != 0)
        return false;

    if (allvertices.size() > std::numeric_limits<qint32>::max() ||
        allindices.size() > std::numeric_limits<qint32>::max())
        return false;

    // Check triangle indices
    for (GLuint index : allindices) {
        if (index >= static_cast<GLuint>(allvertices.size()))
            return false;
    }

    QSaveFile file(filename);

    if (!file.open(QIODevice::WriteOnly))
        return false;

    // Write raw binary data
    auto writeBlock = [&file](const void *data, qint64 size) {
        return file.write(
                   static_cast<const char *>(data), size
                   ) == size;
    };

    // File header: single precision and grid dimensions
    const qint32 header[5] = {
        3,
        0,
        gridnxyz.at(0),
        gridnxyz.at(1),
        gridnxyz.at(2)
    };

    if (!writeBlock(header, sizeof(header)))
        return false;

    // Grid boundaries
    if (!writeBlock(griddimensions.constData(),
                    6 * sizeof(float)))
        return false;

    // Number of vertices and indices
    const qint32 meshsize[2] = {
        static_cast<qint32>(allvertices.size()),
        static_cast<qint32>(allindices.size())
    };

    if (!writeBlock(meshsize, sizeof(meshsize)))
        return false;

    // Vertex coordinates and normals
    for (const VertexNormalData &vertex : allvertices) {

        const float data[6] = {
            vertex.position.x(),
            vertex.position.y(),
            vertex.position.z(),
            vertex.normal.x(),
            vertex.normal.y(),
            vertex.normal.z()
        };

        if (!writeBlock(data, sizeof(data)))
            return false;
    }

    // Triangle indices: convert to Fortran convention
    for (GLuint index : allindices) {

        const qint32 fileindex =
            static_cast<qint32>(index) + 1;

        if (!writeBlock(&fileindex, sizeof(fileindex)))
            return false;
    }

    return file.commit();
}

float isosurface::contourRangeMin() const
{
    return bothsigns ? 0.0f : mincontourvalue;
}


float isosurface::contourRangeMax() const
{
    return bothsigns
               ? qMax(qAbs(mincontourvalue), qAbs(maxcontourvalue))
               : maxcontourvalue;
}

void isosurface::markGeometryGenerated()
{
    geometryGenerated = true;
}

void isosurface::setcompatderiv(bool a){
    compatderiv = a;
}

void isosurface::setcontourvalue(float a){
    contourvalue = a;
}

void isosurface::setfullname(QString a){
    fullname = a;
}

void isosurface::setgridnxyz(int nx, int ny, int nz)
{
    gridnxyz = {nx, ny, nz};
}

void isosurface::setinitialposition(QPoint a){
    initialposition = a;
}

void isosurface::setmaxcontourvalue(float a){
    maxcontourvalue = a;
}

void isosurface::setmincontourvalue(float a){
    mincontourvalue = a;
}

void isosurface::setname(QString a){
    name = a;
    basename = get_basename();
}

void isosurface::setnormalgrad(bool a){
    normalgrad = a && compatderiv;

    if (CHKnormalgrad){
        const QSignalBlocker blocker(CHKnormalgrad);
        CHKnormalgrad->setChecked(normalgrad);
    }
}

void isosurface::setopacity(float a)
{
    if (opacity != a) {
        opacity = a;

        for (VertexNormalData &vertex : allvertices)
            vertex.color.setW(opacity);

        for (VertexNormalData &vertex : oppositevertices)
            vertex.color.setW(opacity);
    }

    const int percentage = qRound(100.0f * opacity);

    if (SLDopacity) {
        const QSignalBlocker blocker(SLDopacity);
        SLDopacity->setValue(percentage);
    }

    if (LBLalpha)
        LBLalpha->setNum(percentage);
}

void isosurface::set_ProjectFolder(QString name){
    ProjectFolder = name;
}

void isosurface::set_ProjectName(QString name){
    ProjectName = name;
}

void isosurface::setshowgridbound(bool a){
    showgridbound = a;

    if (CHKshowgrid){
        const QSignalBlocker blocker(CHKshowgrid);
        CHKshowgrid->setChecked(showgridbound);
    }
}

void isosurface::setsolidsurf(bool a)
{
    solidsurf = a;

    if (RBTsolidsurf && RBTwiresurf) {
        const QSignalBlocker solidBlocker(RBTsolidsurf);
        const QSignalBlocker wireBlocker(RBTwiresurf);

        RBTsolidsurf->setChecked(solidsurf);
        RBTwiresurf->setChecked(!solidsurf);
    }
}

void isosurface::setsurfcolor(QColor a)
{
    if (!a.isValid() || surfcolor == a)
        return;

    const QVector4D shift(
        a.redF()   - surfcolor.redF(),
        a.greenF() - surfcolor.greenF(),
        a.blueF()  - surfcolor.blueF(),
        0.0f
        );

    surfcolor = a;

    for (VertexNormalData &vertex : allvertices)
        vertex.color += shift;
}

void isosurface::settranslucence(bool a){
    translucence = a;
}

void isosurface::setvisible(bool a){
    visible = a;
}

void isosurface::setGeometry(QVector<VertexNormalData> vertices,
                             QVector<GLuint> indices)
{
    allvertices = std::move(vertices);
    allindices = std::move(indices);
}


void isosurface::setOppositeGeometry(
    QVector<VertexNormalData> vertices,
    QVector<GLuint> indices)
{
    oppositevertices = std::move(vertices);
    oppositeindices = std::move(indices);
}


void isosurface::clearOppositeGeometry()
{
    oppositevertices.clear();
    oppositeindices.clear();
}


const QVector<VertexNormalData> &isosurface::vertices() const
{
    return allvertices;
}


const QVector<GLuint> &isosurface::indices() const
{
    return allindices;
}


const QVector<VertexNormalData> &isosurface::oppositeVertices() const
{
    return oppositevertices;
}


const QVector<GLuint> &isosurface::oppositeIndices() const
{
    return oppositeindices;
}


bool isosurface::getBothSigns() const
{
    return bothsigns;
}


void isosurface::setBothSigns(bool enabled)
{
    bothsigns = enabled;
}


bool isosurface::getSingleSignNegative() const
{
    return bothsigns
               ? singleSignNegative
               : contourvalue < 0.0f;
}

bool isosurface::getLogarithmicScale() const
{
    return logarithmicScale;
}


int isosurface::getLogdlt() const
{
    return logdlt;
}


void isosurface::restoreContourScale(
    bool logarithmic,
    int sensitivity)
{
    logarithmicScale = logarithmic;
    logdlt = qBound(1, sensitivity, 3);

    if (RBTscalelog && RBTscalelin) {
        const QSignalBlocker logBlocker(RBTscalelog);
        const QSignalBlocker linBlocker(RBTscalelin);

        RBTscalelog->setChecked(logarithmicScale);
        RBTscalelin->setChecked(!logarithmicScale);
    }

    if (SPBsensitive) {
        const QSignalBlocker blocker(SPBsensitive);

        SPBsensitive->setValue(logdlt);
        SPBsensitive->setVisible(logarithmicScale);
    }

    if (LBLsensitive)
        LBLsensitive->setVisible(logarithmicScale);

    updateContourControls();
}

void isosurface::restoreContourState(
    float contour,
    bool bothSigns,
    bool negativeSingleSign)
{
    setBothSigns(bothSigns);

    if (bothsigns) {
        singleSignNegative = negativeSingleSign;
        setcontourvalue(qAbs(contour));
    } else {
        setcontourvalue(contour);
        singleSignNegative = contourvalue < 0.0f;
    }

    if (CHKbothsigns) {
        const QSignalBlocker blocker(CHKbothsigns);
        CHKbothsigns->setChecked(bothsigns);
    }

    updateContourControls();
}

QColor isosurface::getOppositeColor() const
{
    return oppositecolor;
}


void isosurface::setOppositeColor(const QColor &color)
{
    oppositecolor = color;
}


void isosurface::shiftVertexColors(const QVector4D &shift)
{
    for (VertexNormalData &vertex : allvertices)
        vertex.color += shift;

    for (VertexNormalData &vertex : oppositevertices)
        vertex.color += shift;
}

/*******************************************************************************************************/
/********************************  Class editIsoSurfaceDialog  implementation  *******************************/
/*******************************************************************************************************/

editIsoSurfaceDialog::editIsoSurfaceDialog(QWidget *parent) : QDialog(parent)
{

}

void editIsoSurfaceDialog::reject(){
    emit closed();
}
void editIsoSurfaceDialog::closeEvent(QCloseEvent *event){
    event->ignore();
    this->setVisible(false);
    emit closed();
    event->accept();
}
