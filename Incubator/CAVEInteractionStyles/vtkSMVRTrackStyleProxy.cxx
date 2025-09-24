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

  vtkSMRenderViewProxy* proxy = this->GetActiveViewProxy();
  if (proxy)
  {
    vtkSMPropertyHelper(proxy, "EyeSeparation").Get(&(this->EyeSeparation), 1);
    std::cout << "Got the initial property from the proxy: " << this->EyeSeparation << std::endl;
  }
  else
  {
    std::cout << "Grrrrr, must be too early to get the active view proxy?" << std::endl;
    this->EyeSeparation = 0.065;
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
  std::cout << this->GetObjectDescription() << " -> UpdateVTKObjects()" << std::endl;

  vtkSMDoubleVectorProperty* dvp;
  dvp = vtkSMDoubleVectorProperty::SafeDownCast(this->GetProperty("EyeSeparation"));
  double value = dvp->GetElement(0);
  this->EyeSeparation = value;

  std::cout << this->GetObjectDescription() << " -> UpdateVTKObjects()"
            << ", EyeSeparation = " << this->EyeSeparation << std::endl;

  vtkSMRenderViewProxy* proxy = vtkSMRenderViewProxy::SafeDownCast(this->ControlledProxy);
  if (proxy)
  {
    std::cout << "    Setting it for real" << std::endl;
    vtkSMPropertyHelper(this->ControlledProxy, "EyeSeparation")
      .Set(&(this->EyeSeparation), 1);
  }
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

// ----------------------------------------------------------------------------
void vtkSMVRTrackStyleProxy::SetEyeSeparation(double separation)
{
  std::cout << this->GetObjectDescription() << "SetEyeSeparation(" << separation
            << ")" << std::endl;
  this->EyeSeparation = separation;
  vtkSMPropertyHelper(this->ControlledProxy, "EyeSeparation")
      .Set(&(this->EyeSeparation), 1);
}

// ----------------------------------------------------------------------------
double vtkSMVRTrackStyleProxy::GetEyeSeparation()
{
  std::cout << this->GetObjectDescription() << " -> GetEyeSeparation()" << std::endl;
  return this->EyeSeparation;
}
