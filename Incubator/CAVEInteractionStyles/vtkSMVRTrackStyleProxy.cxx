// SPDX-FileCopyrightText: Copyright (c) Kitware Inc.
// SPDX-FileCopyrightText: Copyright (c) Sandia Corporation
// SPDX-License-Identifier: BSD-3-Clause
#include "vtkSMVRTrackStyleProxy.h"

#include "vtkMatrix4x4.h"
#include "vtkObjectFactory.h"
#include "vtkPVXMLElement.h"
#include "vtkSMDoubleVectorProperty.h"
#include "vtkSMPropertyHelper.h"
#include "vtkSMProxy.h"
#include "vtkSMProxyLocator.h"
#include "vtkSMRenderViewProxy.h"
#include "vtkStringFormatter.h"
#include "vtkVRQueue.h"

#include <algorithm>
#include <sstream>

// ----------------------------------------------------------------------------
vtkStandardNewMacro(vtkSMVRTrackStyleProxy);

// ----------------------------------------------------------------------------
vtkSMVRTrackStyleProxy::vtkSMVRTrackStyleProxy()
  : Superclass()
{
  this->AddTrackerRole("Tracker");
  this->EyeSeparation = 0.065;
}

// ----------------------------------------------------------------------------
void vtkSMVRTrackStyleProxy::SetControlledProxy(vtkSMProxy* proxy)
{
  this->Superclass::SetControlledProxy(proxy);

  // The render view proxy exposes methods that retrieve the display configuration
  // from the server (initialized from pvx). Query that here to get the initial
  // value to set on the property.
  vtkSMRenderViewProxy* rvProxy = vtkSMRenderViewProxy::SafeDownCast(proxy);
  if (rvProxy)
  {
    vtkSMPropertyHelper(rvProxy, "EyeSeparation").Get(&(this->EyeSeparation), 1);
    vtkSMDoubleVectorProperty* dvp;
    dvp = vtkSMDoubleVectorProperty::SafeDownCast(this->GetProperty("EyeSeparation"));
    dvp->SetElement(0, this->EyeSeparation);

    int numViewers = rvProxy->GetNumberOfViewers();
    if (numViewers > 1)
    {
      std::cout << "Need to clear and re-add roles for " << numViewers << " viewers" << std::endl;
      this->ClearAllRoles();
      for (int i = 0; i < numViewers; ++i)
      {
        std::string role("Tracker");
        this->AddTrackerRole(role + vtk::to_string(rvProxy->GetId(i)));
      }

      this->InvokeEvent(Superclass::INTERACTOR_STYLE_REQUEST_CONFIGURE);
    }
  }
}

// ----------------------------------------------------------------------------
void vtkSMVRTrackStyleProxy::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
}

//----------------------------------------------------------------------------
bool vtkSMVRTrackStyleProxy::Update()
{
  if (this->ControlledProxy != nullptr && this->ControlledPropertyName != nullptr &&
    this->ControlledPropertyName[0] != '\0')
  {
    vtkSMPropertyHelper(this->ControlledProxy, this->ControlledPropertyName)
      .Set(*this->TrackerMatrix->Element, 16);
  }

  this->ControlledProxy->UpdateVTKObjects();

  return true;
}

// ----------------------------------------------------------------------------
void vtkSMVRTrackStyleProxy::UpdateVTKObjects()
{
  // Because vtkSMVRTrackStyleProxy doesn't hold a VTKObject(), the "command" attribute
  // will never get called, but UpdateVTKObjects() will get called whenever any
  // property changes, so we override it here to manually query any property values
  // of interest and apply them where needed.
  vtkSMDoubleVectorProperty* dvp;
  dvp = vtkSMDoubleVectorProperty::SafeDownCast(this->GetProperty("EyeSeparation"));
  double value = dvp->GetElement(0);
  this->EyeSeparation = value;

  vtkSMRenderViewProxy* proxy = vtkSMRenderViewProxy::SafeDownCast(this->ControlledProxy);
  if (proxy)
  {
    vtkSMPropertyHelper(this->ControlledProxy, "EyeSeparation").Set(&(this->EyeSeparation), 1);
  }

  this->Superclass::UpdateVTKObjects();
}

// ----------------------------------------------------------------------------
void vtkSMVRTrackStyleProxy::HandleTracker(const vtkVREvent& event)
{
  std::string role = this->GetTrackerRole(event.name);

  if (role == "Tracker")
  {
    this->TrackerMatrix->DeepCopy(event.data.tracker.matrix);
  }
}
