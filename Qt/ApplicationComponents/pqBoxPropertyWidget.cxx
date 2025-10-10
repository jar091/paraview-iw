// SPDX-FileCopyrightText: Copyright (c) Kitware Inc.
// SPDX-FileCopyrightText: Copyright (c) Sandia Corporation
// SPDX-License-Identifier: BSD-3-Clause
#include "pqBoxPropertyWidget.h"
#include "ui_pqBoxPropertyWidget.h"

#include "pqActiveObjects.h"
#include "pqUndoStack.h"
#include "pqWidgetUtilities.h"

#include "vtkMath.h"
#include "vtkMatrix4x4.h"
#include "vtkSMNewWidgetRepresentationProxy.h"
#include "vtkSMProperty.h"
#include "vtkSMPropertyGroup.h"
#include "vtkSMPropertyHelper.h"
#include "vtkSMUncheckedPropertyHelper.h"
#include "vtkTransform.h"

#include <QCoreApplication>
#include <QPlainTextEdit>
#include <QRegularExpression>

//-----------------------------------------------------------------------------
class pqBoxPropertyWidget::pqUi : public Ui::BoxPropertyWidget
{
};
namespace
{
//-----------------------------------------------------------------------------
// Parse 16 doubles from text
bool parseMatrixText(const QString& text, double m[16])
{
  QRegularExpression re(QLatin1String("[-+]?((\\d+\\.?\\d*)|(\\.\\d+))([eE][-+]?\\d+)?"));
  QRegularExpressionMatchIterator it = re.globalMatch(text);
  int count = 0;
  while (it.hasNext() && count < 16)
  {
    const auto match = it.next();
    m[count++] = match.captured(0).toDouble();
  }
  if (count != 16)
  {
    vtkGenericWarningMacro(<< "InteractiveBox Matrix: expected 16 values, found " << count
                           << ". Input may be incomplete or invalid.");
    return false;
  }
  // If there are extra values beyond 16, warn and ignore them.
  if (it.hasNext())
  {
    vtkGenericWarningMacro(<< "InteractiveBox Matrix: extra values beyond 16 were provided;"
                           << " they will be ignored.");
  }
  return true;
}

//-----------------------------------------------------------------------------
// Compose 4x4 from PRS (deg for rotation)
void composeMatrixFromPRS(
  const double pos[3], const double rotDeg[3], const double scale[3], double m[16])
{
  vtkNew<vtkTransform> t;
  t->Identity();
  t->Translate(const_cast<double*>(pos));
  t->RotateZ(rotDeg[2]);
  t->RotateX(rotDeg[0]);
  t->RotateY(rotDeg[1]);
  t->Scale(const_cast<double*>(scale));

  vtkMatrix4x4* M = t->GetMatrix();
  for (int r = 0; r < 4; ++r)
  {
    for (int c = 0; c < 4; ++c)
    {
      m[r * 4 + c] = M->GetElement(r, c);
    }
  }
}

//-----------------------------------------------------------------------------
// Decompose 4x4 to PRS (deg for rotation)
void decomposeMatrixToPRS(const double m[16], double pos[3], double rotDeg[3], double scale[3])
{
  vtkNew<vtkMatrix4x4> M;
  for (int r = 0; r < 4; ++r)
  {
    for (int c = 0; c < 4; ++c)
    {
      M->SetElement(r, c, m[r * 4 + c]);
    }
  }

  vtkNew<vtkTransform> t;
  t->SetMatrix(M);
  t->GetPosition(pos);
  t->GetOrientation(rotDeg);
  t->GetScale(scale);
}
} // end namespace

//-----------------------------------------------------------------------------
pqBoxPropertyWidget::pqBoxPropertyWidget(
  vtkSMProxy* smproxy, vtkSMPropertyGroup* smgroup, QWidget* parentObject, bool hideReferenceBounds)
  : Superclass("representations", "BoxWidgetRepresentation", smproxy, smgroup, parentObject)
  , Ui(new pqBoxPropertyWidget::pqUi())
  , BoxIsRelativeToInput(false)
{
  this->Ui->setupUi(this);
  pqWidgetUtilities::formatChildTooltips(this);

  this->SMGroup = smgroup;
  this->Position = smgroup->GetProperty("Position");
  this->Rotation = smgroup->GetProperty("Rotation");
  this->Scale = smgroup->GetProperty("Scale");

  vtkSMProxy* wdgProxy = this->widgetProxy();

  // Let's link some of the UI elements that only affect the interactive widget
  // properties without affecting properties on the main proxy.
  this->WidgetLinks.addPropertyLink(this->Ui->enableTranslation, "checked", SIGNAL(toggled(bool)),
    wdgProxy, wdgProxy->GetProperty("TranslationEnabled"));
  this->WidgetLinks.addPropertyLink(this->Ui->enableScaling, "checked", SIGNAL(toggled(bool)),
    wdgProxy, wdgProxy->GetProperty("ScalingEnabled"));
  this->WidgetLinks.addPropertyLink(this->Ui->enableRotation, "checked", SIGNAL(toggled(bool)),
    wdgProxy, wdgProxy->GetProperty("RotationEnabled"));
  this->WidgetLinks.addPropertyLink(this->Ui->enableMoveFaces, "checked", SIGNAL(toggled(bool)),
    wdgProxy, wdgProxy->GetProperty("MoveFacesEnabled"));

  if (vtkSMProperty* position = this->Position)
  {
    this->addPropertyLink(
      this->Ui->translateX, "text2", SIGNAL(textChangedAndEditingFinished()), position, 0);
    this->addPropertyLink(
      this->Ui->translateY, "text2", SIGNAL(textChangedAndEditingFinished()), position, 1);
    this->addPropertyLink(
      this->Ui->translateZ, "text2", SIGNAL(textChangedAndEditingFinished()), position, 2);
    this->Ui->labelTranslate->setText(
      QCoreApplication::translate("ServerManagerXML", position->GetXMLLabel()));
    QString tooltip = this->getTooltip(position);
    this->Ui->translateX->setToolTip(tooltip);
    this->Ui->translateY->setToolTip(tooltip);
    this->Ui->translateZ->setToolTip(tooltip);
    this->Ui->labelTranslate->setToolTip(tooltip);
  }
  else
  {
    this->Ui->labelTranslate->hide();
    this->Ui->translateX->hide();
    this->Ui->translateY->hide();
    this->Ui->translateZ->hide();

    // see WidgetLinks above.
    this->Ui->enableTranslation->setChecked(false);
    this->Ui->enableTranslation->hide();
  }

  if (vtkSMProperty* rotation = this->Rotation)
  {
    this->addPropertyLink(
      this->Ui->rotateX, "text2", SIGNAL(textChangedAndEditingFinished()), rotation, 0);
    this->addPropertyLink(
      this->Ui->rotateY, "text2", SIGNAL(textChangedAndEditingFinished()), rotation, 1);
    this->addPropertyLink(
      this->Ui->rotateZ, "text2", SIGNAL(textChangedAndEditingFinished()), rotation, 2);
    this->Ui->labelRotate->setText(
      QCoreApplication::translate("ServerManagerXML", rotation->GetXMLLabel()));
    QString tooltip = this->getTooltip(rotation);
    this->Ui->rotateX->setToolTip(tooltip);
    this->Ui->rotateY->setToolTip(tooltip);
    this->Ui->rotateZ->setToolTip(tooltip);
    this->Ui->labelRotate->setToolTip(tooltip);
  }
  else
  {
    this->Ui->labelRotate->hide();
    this->Ui->rotateX->hide();
    this->Ui->rotateY->hide();
    this->Ui->rotateZ->hide();

    // see WidgetLinks above.
    this->Ui->enableRotation->setChecked(false);
    this->Ui->enableRotation->hide();
  }

  if (vtkSMProperty* scale = this->Scale)
  {
    this->addPropertyLink(
      this->Ui->scaleX, "text2", SIGNAL(textChangedAndEditingFinished()), scale, 0);
    this->addPropertyLink(
      this->Ui->scaleY, "text2", SIGNAL(textChangedAndEditingFinished()), scale, 1);
    this->addPropertyLink(
      this->Ui->scaleZ, "text2", SIGNAL(textChangedAndEditingFinished()), scale, 2);
    this->Ui->labelScale->setText(
      QCoreApplication::translate("ServerManagerXML", scale->GetXMLLabel()));
    QString tooltip = this->getTooltip(scale);
    this->Ui->scaleX->setToolTip(tooltip);
    this->Ui->scaleY->setToolTip(tooltip);
    this->Ui->scaleZ->setToolTip(tooltip);
    this->Ui->labelScale->setToolTip(tooltip);
  }
  else
  {
    this->Ui->labelScale->hide();
    this->Ui->scaleX->hide();
    this->Ui->scaleY->hide();
    this->Ui->scaleZ->hide();

    // see WidgetLinks above.
    this->Ui->enableScaling->setChecked(false);
    this->Ui->enableScaling->hide();
    this->Ui->enableMoveFaces->setChecked(false);
    this->Ui->enableMoveFaces->hide();
  }

  auto useRefBounds = smgroup->GetProperty("UseReferenceBounds");
  auto refBounds = smgroup->GetProperty("ReferenceBounds");
  if (useRefBounds && refBounds)
  {
    this->addPropertyLink(
      this->Ui->useReferenceBounds, "checked", SIGNAL(toggled(bool)), useRefBounds);
    this->addPropertyLink(
      this->Ui->xmin, "text2", SIGNAL(textChangedAndEditingFinished()), refBounds, 0);
    this->addPropertyLink(
      this->Ui->xmax, "text2", SIGNAL(textChangedAndEditingFinished()), refBounds, 1);
    this->addPropertyLink(
      this->Ui->ymin, "text2", SIGNAL(textChangedAndEditingFinished()), refBounds, 2);
    this->addPropertyLink(
      this->Ui->ymax, "text2", SIGNAL(textChangedAndEditingFinished()), refBounds, 3);
    this->addPropertyLink(
      this->Ui->zmin, "text2", SIGNAL(textChangedAndEditingFinished()), refBounds, 4);
    this->addPropertyLink(
      this->Ui->zmax, "text2", SIGNAL(textChangedAndEditingFinished()), refBounds, 5);
  }
  else
  {
    this->Ui->referenceBoundsLabel->hide();
    this->Ui->referenceBoundsHLine->hide();
    this->Ui->useReferenceBounds->hide();
    this->Ui->xmin->hide();
    this->Ui->xmax->hide();
    this->Ui->ymin->hide();
    this->Ui->ymax->hide();
    this->Ui->zmin->hide();
    this->Ui->zmax->hide();

    // if `ReferenceBounds` or `UseReferenceBounds` is not present,
    // the box is either using the input bounds as reference (e.g. Transform) or
    // isn't i.e relative to unit box.  To determine that, let's if "Input" is part
    // of the property group.
    this->BoxIsRelativeToInput = (smgroup->GetProperty("Input") != nullptr);
    vtkSMPropertyHelper(wdgProxy, "UseReferenceBounds").Set(0);
    wdgProxy->UpdateVTKObjects();
  }

  if (hideReferenceBounds)
  {
    this->Ui->referenceBoundsLabel->hide();
    this->Ui->referenceBoundsHLine->hide();
    this->Ui->useReferenceBounds->hide();
    this->Ui->xmin->hide();
    this->Ui->xmax->hide();
    this->Ui->ymin->hide();
    this->Ui->ymax->hide();
    this->Ui->zmin->hide();
    this->Ui->zmax->hide();
  }

  this->connect(&this->WidgetLinks, SIGNAL(qtWidgetChanged()), SLOT(render()));
  // When any SM property linked through pqPropertyWidget::links() changes,
  // update the matrix text if currently on the Matrix tab.
  this->connect(&this->links(), SIGNAL(smPropertyChanged()), SLOT(onSMPropertiesChanged()));

  // link show3DWidget checkbox
  this->connect(this->Ui->show3DWidget, SIGNAL(toggled(bool)), SLOT(setWidgetVisible(bool)));
  this->Ui->show3DWidget->connect(
    this, SIGNAL(widgetVisibilityToggled(bool)), SLOT(setChecked(bool)));
  this->setWidgetVisible(this->Ui->show3DWidget->isChecked());

  QObject::connect(this->Ui->resetBounds, &QAbstractButton::clicked,
    [this, wdgProxy](bool)
    {
      auto bbox = this->dataBounds(this->Ui->visibleBoundsOnly->isChecked());
      if (!bbox.IsValid())
      {
        return;
      }
      if (this->BoxIsRelativeToInput ||
        vtkSMUncheckedPropertyHelper(wdgProxy, "UseReferenceBounds").GetAsInt() == 1)
      {
        double bds[6];
        bbox.GetBounds(bds);
        vtkSMPropertyHelper(wdgProxy, "ReferenceBounds").Set(bds, 6);

        const double scale[3] = { 1, 1, 1 };
        vtkSMPropertyHelper(wdgProxy, "Scale").Set(scale, 3);

        const double pos[3] = { 0, 0, 0 };
        vtkSMPropertyHelper(wdgProxy, "Position").Set(pos, 3);

        const double orient[3] = { 0, 0, 0 };
        vtkSMPropertyHelper(wdgProxy, "Rotation").Set(orient, 3);
      }
      else
      {
        double bds[6] = { 0, 1, 0, 1, 0, 1 };
        vtkSMPropertyHelper(wdgProxy, "ReferenceBounds").Set(bds, 6);

        double lengths[3];
        bbox.GetLengths(lengths);
        vtkSMPropertyHelper(wdgProxy, "Scale").Set(lengths, 3);

        const double orient[3] = { 0, 0, 0 };
        vtkSMPropertyHelper(wdgProxy, "Rotation").Set(orient, 3);

        vtkSMPropertyHelper(wdgProxy, "Position").Set(bbox.GetMinPoint(), 3);
      }
      wdgProxy->UpdateVTKObjects();
      Q_EMIT this->changeAvailable();
      if (this->PlaceWidgetConnection)
      {
        QObject::disconnect(this->PlaceWidgetConnection);
      }
      this->PlaceWidgetConnection = QObject::connect(&pqActiveObjects::instance(),
        &pqActiveObjects::dataUpdated, this, &pqBoxPropertyWidget::placeWidget);
      this->render();
    });

  if (this->Ui->tabWidget)
  {
    // Ensure fields page is selected by default
    this->Ui->tabWidget->setCurrentWidget(this->Ui->fieldsPage);
    this->connect(this->Ui->tabWidget, SIGNAL(currentChanged(int)), SLOT(onTabChanged(int)));
    if (this->Ui->matrixEdit)
    {
      this->connect(this->Ui->matrixEdit, SIGNAL(textChanged()), SLOT(matrixTextEdited()));
    }

    // Disable matrix tab if required properties are missing (need Position, Rotation, Scale)
    if (!this->Position || !this->Scale || !this->Rotation)
    {
      int idx = this->Ui->tabWidget->indexOf(this->Ui->matrixPage);
      if (idx >= 0)
      {
        this->Ui->tabWidget->setTabEnabled(idx, false);
      }
    }
  }
}

//-----------------------------------------------------------------------------
pqBoxPropertyWidget::~pqBoxPropertyWidget() = default;

//-----------------------------------------------------------------------------
void pqBoxPropertyWidget::apply()
{
  // If currently in matrix tab, push current matrix text into unchecked properties first.
  if (this->Ui->tabWidget && this->Ui->tabWidget->currentWidget() == this->Ui->matrixPage)
  {
    double m[16];
    if (this->Ui->matrixEdit && parseMatrixText(this->Ui->matrixEdit->toPlainText(), m))
    {
      if (this->Position && this->Scale)
      {
        double pos[3] = { 0, 0, 0 };
        double rot[3] = { 0, 0, 0 };
        double scl[3] = { 1, 1, 1 };
        decomposeMatrixToPRS(m, pos, rot, scl);
        vtkSMUncheckedPropertyHelper(this->Position).Set(pos, 3);
        if (this->Rotation)
        {
          vtkSMUncheckedPropertyHelper(this->Rotation).Set(rot, 3);
        }
        vtkSMUncheckedPropertyHelper(this->Scale).Set(scl, 3);
      }
    }
  }

  this->Superclass::apply();

  if (this->Ui->tabWidget && this->Ui->tabWidget->currentWidget() == this->Ui->matrixPage)
  {
    this->fillMatrixTextFromProperties();
  }
}

//-----------------------------------------------------------------------------
void pqBoxPropertyWidget::reset()
{
  this->Superclass::reset();
  if (this->Ui->tabWidget && this->Ui->tabWidget->currentWidget() == this->Ui->matrixPage)
  {
    this->fillMatrixTextFromProperties();
  }
}

//-----------------------------------------------------------------------------
void pqBoxPropertyWidget::placeWidget()
{
  auto wdgProxy = this->widgetProxy();
  if (this->BoxIsRelativeToInput || vtkSMPropertyHelper(wdgProxy, "UseReferenceBounds").GetAsInt())
  {
    auto bbox = this->dataBounds(this->Ui->visibleBoundsOnly->isChecked());
    if (bbox.IsValid())
    {
      double bds[6];
      bbox.GetBounds(bds);

      vtkSMPropertyHelper(wdgProxy, "PlaceWidget").Set(bds, 6);
      wdgProxy->UpdateVTKObjects();
    }
  }
  else
  {
    double bds[6] = { 0, 1, 0, 1, 0, 1 };
    vtkSMPropertyHelper(wdgProxy, "PlaceWidget").Set(bds, 6);
    wdgProxy->UpdateVTKObjects();
  }
}

//-----------------------------------------------------------------------------
void pqBoxPropertyWidget::onTabChanged(int index)
{
  if (!this->Ui->tabWidget)
  {
    return;
  }
  bool matrixMode = (this->Ui->tabWidget->widget(index) == this->Ui->matrixPage);
  if (matrixMode)
  {
    // When switching to matrix mode, compose from current PRS values
    if (this->Position && this->Scale)
    {
      double pos[3] = { 0, 0, 0 };
      double rot[3] = { 0, 0, 0 };
      double scl[3] = { 1, 1, 1 };
      if (this->Position)
      {
        vtkSMUncheckedPropertyHelper p(this->Position);
        for (int i = 0; i < 3; ++i)
        {
          pos[i] = p.GetAsDouble(i);
        }
      }
      if (this->Rotation)
      {
        vtkSMUncheckedPropertyHelper r(this->Rotation);
        for (int i = 0; i < 3; ++i)
        {
          rot[i] = r.GetAsDouble(i);
        }
      }
      if (this->Scale)
      {
        vtkSMUncheckedPropertyHelper s(this->Scale);
        for (int i = 0; i < 3; ++i)
        {
          scl[i] = s.GetAsDouble(i);
        }
      }
      double m[16];
      composeMatrixFromPRS(pos, rot, scl, m);
      // show in text
      if (this->Ui->matrixEdit)
      {
        QString txt;
        for (int rId = 0; rId < 4; ++rId)
        {
          for (int cId = 0; cId < 4; ++cId)
          {
            txt += QString::number(m[rId * 4 + cId], 'g', 16);
            if (cId < 3)
            {
              txt += QLatin1String(" ");
            }
          }
          if (rId < 3)
          {
            txt += QLatin1String("\n");
          }
        }
        this->InProgrammaticMatrixEdit = true;
        this->Ui->matrixEdit->setPlainText(txt);
        this->InProgrammaticMatrixEdit = false;
      }
    }
  }
  else
  {
    // Map current matrix text back to properties at the unchecked level
    if (!this->Ui->matrixEdit)
    {
      return;
    }
    double m[16];
    if (parseMatrixText(this->Ui->matrixEdit->toPlainText(), m))
    {
      bool changed = false;
      if (this->Position && this->Scale)
      {
        double pos[3], rot[3], scl[3];
        decomposeMatrixToPRS(m, pos, rot, scl);
        vtkSMUncheckedPropertyHelper(this->Position).Set(pos, 3);
        if (this->Rotation)
        {
          vtkSMUncheckedPropertyHelper(this->Rotation).Set(rot, 3);
        }
        vtkSMUncheckedPropertyHelper(this->Scale).Set(scl, 3);
        changed = true;
      }
      if (changed)
      {
        Q_EMIT this->changeAvailable();
      }
    }
  }
}

//-----------------------------------------------------------------------------
void pqBoxPropertyWidget::fillMatrixTextFromProperties()
{
  if (!this->Ui->matrixEdit)
  {
    return;
  }
  double m[16] = { 0 };
  bool haveMatrix = false;
  if (this->Position && this->Scale)
  {
    double pos[3] = { 0, 0, 0 };
    double rot[3] = { 0, 0, 0 };
    double scl[3] = { 1, 1, 1 };
    if (this->Position)
    {
      vtkSMUncheckedPropertyHelper p(this->Position);
      for (int i = 0; i < 3; ++i)
      {
        pos[i] = p.GetAsDouble(i);
      }
    }
    if (this->Rotation)
    {
      vtkSMUncheckedPropertyHelper r(this->Rotation);
      for (int i = 0; i < 3; ++i)
      {
        rot[i] = r.GetAsDouble(i);
      }
    }
    if (this->Scale)
    {
      vtkSMUncheckedPropertyHelper s(this->Scale);
      for (int i = 0; i < 3; ++i)
      {
        scl[i] = s.GetAsDouble(i);
      }
    }
    composeMatrixFromPRS(pos, rot, scl, m);
    haveMatrix = true;
  }

  if (haveMatrix)
  {
    QString txt;
    for (int r = 0; r < 4; ++r)
    {
      for (int c = 0; c < 4; ++c)
      {
        txt += QString::number(m[r * 4 + c], 'g', 16);
        if (c < 3)
        {
          txt += QLatin1String(" ");
        }
      }
      if (r < 3)
      {
        txt += QLatin1String("\n");
      }
    }
    this->InProgrammaticMatrixEdit = true;
    this->Ui->matrixEdit->setPlainText(txt);
    this->InProgrammaticMatrixEdit = false;
  }
  else
  {
    vtkGenericWarningMacro(<< "InteractiveBox Matrix: cannot compose matrix because required"
                           << " properties are missing for proxy "
                           << (this->proxy() ? this->proxy()->GetXMLName() : "(null)"));
  }
}

//-----------------------------------------------------------------------------
void pqBoxPropertyWidget::matrixTextEdited()
{
  if (this->InProgrammaticMatrixEdit)
  {
    return;
  }
  Q_EMIT this->changeAvailable();
}

//-----------------------------------------------------------------------------
void pqBoxPropertyWidget::onSMPropertiesChanged()
{
  if (this->Ui->tabWidget && this->Ui->tabWidget->currentWidget() == this->Ui->matrixPage)
  {
    this->fillMatrixTextFromProperties();
  }
}
