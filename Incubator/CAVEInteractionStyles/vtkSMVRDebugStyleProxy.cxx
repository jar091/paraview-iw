// SPDX-FileCopyrightText: Copyright (c) Kitware Inc.
// SPDX-FileCopyrightText: Copyright (c) Sandia Corporation
// SPDX-License-Identifier: BSD-3-Clause
#include "vtkSMVRDebugStyleProxy.h"

#include "vtkCamera.h"
#include "vtkMatrix4x4.h"
#include "vtkNew.h"
#include "vtkObjectFactory.h"
#include "vtkPVXMLElement.h"
#include "vtkSMPropertyHelper.h"
#include "vtkSMProxy.h"
#include "vtkSMRenderViewProxy.h"
#include "vtkTransform.h"
#include "vtkVRQueue.h"

#include "pqActiveObjects.h"
#include "pqRenderView.h"
#include "pqView.h"

#include <algorithm>
#include <sstream>

// ----------------------------------------------------------------------------
vtkStandardNewMacro(vtkSMVRDebugStyleProxy);

// ----------------------------------------------------------------------------
vtkSMVRDebugStyleProxy::vtkSMVRDebugStyleProxy()
  : Superclass()
{
  this->AddButtonRole("up");
  this->AddButtonRole("left");
  this->AddButtonRole("right");
  this->AddButtonRole("down");
  this->AddValuatorRole("Mouse Position X");
  this->AddValuatorRole("Mouse Position Y");
  this->EnableReport = false;
}

// ----------------------------------------------------------------------------
void vtkSMVRDebugStyleProxy::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);

  os << indent << "EnableReport: " << this->EnableReport << endl;
}

// ----------------------------------------------------------------------------
bool vtkSMVRDebugStyleProxy::Update()
{
  if (this->ControlledProxy == nullptr || this->ControlledPropertyName == nullptr)
  {
    vtkWarningMacro("Cannot operate without a controlled proxy and property");
    return true;
  }

  double camFocalPoint[3];
  vtkSMPropertyHelper(this->ControlledProxy,"CameraFocalPoint").Get(camFocalPoint, 3);

  double camPosition[3];
  vtkSMPropertyHelper(this->ControlledProxy,"CameraPosition").Get(camPosition, 3);

  double camViewUp[3];
  vtkSMPropertyHelper(this->ControlledProxy,"CameraViewUp").Get(camViewUp, 3);

  double angle=0.5;
  double axis[3], newFocalPoint[3];
  vtkNew<vtkTransform> trans;
  trans->Identity();

  double yAxis[3];
  yAxis[0] = camFocalPoint[0] - camPosition[0];
  yAxis[1] = camFocalPoint[1] - camPosition[1];
  yAxis[2] = camFocalPoint[2] - camPosition[2];
  std::cout<<"YAxis1: "<<yAxis[0]<<" "<<yAxis[1]<<" "<<yAxis[2]<<std::endl;
  vtkMath::Cross(camViewUp, yAxis, axis);

  // temporarily set the view up with the transformation applied
  // to avoid bad cross product computations during SetFocalPoint call
//  this->GetViewUp(savedViewUp);
//  trans->RotateWXYZ(angle*this->MoveX, axis);
//  trans->TransformPoint(camViewUp, camViewUp);
//  trans->Identity();

  // translate the camera to the origin,
  // rotate about axis,
  // translate back again
  trans->Translate(+camPosition[0], +camPosition[1], +camPosition[2]);
  trans->RotateWXYZ(-angle*this->MoveX, camViewUp);
  trans->RotateWXYZ(angle*this->MoveY, axis);
  trans->Translate(-camPosition[0], -camPosition[1], -camPosition[2]);

  // now transform focal point

  // restore the previous ViewUp vector
//  this->ViewUp[0] = savedViewUp[0];
// this->ViewUp[1] = savedViewUp[1];
// this->ViewUp[2] = savedViewUp[2];
  // this is needed since the last time Modified was called (in SetFocalPoint),
  // the ViewUp was not same as savedViewUp. Since we're changing its value
  // here, we need to fire Modified event. We don't call `SetViewUp` since we
  // don't want the computation of the view transform to happen again.
//  this->Modified();

//  vtkNew<vtkTransform> trans;
//  trans->Identity();
//  trans->Translate(camFocalPoint[0] - camPosition[0], camFocalPoint[1] - camPosition[1], camFocalPoint[2] - camPosition[2]);
//  trans->RotateX(5);
//  trans->Translate( - camFocalPoint[0] + camPosition[0], - camFocalPoint[1] + camPosition[1], - camFocalPoint[2] + camPosition[2]);
//  trans->TransformPoint(camFocalPoint, camFocalPoint);
  //std::cout<<camFocalPoint[0] <<" " << camFocalPoint [ 1] << " " << camFocalPoint[2] <<std::endl;

/*  vtkMatrix4x4::Multiply4x4(trans->GetMatrix(), navMat, navMat);

  this->UpdateMatrixProperty(
    this->ControlledProxy, this->ControlledPropertyName, navMat);*/

  trans->TransformPoint(camFocalPoint, camFocalPoint);

  trans->Identity();

  int upDown = 0;
  upDown += this->Up ? 1 : 0;
  upDown += this->Down ? -1 : 0;
  vtkMath::MultiplyScalar(yAxis, 0.005 * upDown);
  std::cout<<"YAxis: "<< upDown << " " <<yAxis[0]<<" "<<yAxis[1]<<" "<<yAxis[2]<<std::endl;
  trans->Translate(yAxis);

  int leftRight = 0;
  leftRight += this->Left ? 1 : 0;
  leftRight += this->Right ? -1 : 0;
  vtkMath::MultiplyScalar(axis, 0.005 * leftRight);
  trans->Translate(axis);

  trans->TransformPoint(camPosition, camPosition);
  vtkSMPropertyHelper(this->ControlledProxy,"CameraPosition").Set(camPosition, 3);

  trans->TransformPoint(camFocalPoint, camFocalPoint);
  vtkSMPropertyHelper(this->ControlledProxy,"CameraFocalPoint").Set(camFocalPoint, 3);

  this->ControlledProxy->UpdateVTKObjects();
  this->MoveX = 0;
  this->MoveY = 0;
  return true;
}
// ----------------------------------------------------------------------------
void vtkSMVRDebugStyleProxy::HandleButton(const vtkVREvent& event)
{
  std::string role = this->GetButtonRole(event.name);
  if (role == "up")
  {
    std::cout<<"Up: "<< event.data.button.state << std::endl;
    this->Up = event.data.button.state > 0;
  }
  if (role == "left")
  {
    this->Left = event.data.button.state > 0;
  }
  if (role == "right")
  {
    this->Right = event.data.button.state > 0;
  }
  if (role == "down")
  {
    this->Down = event.data.button.state > 0;
  }

  if (event.data.button.state == 1)
  {
    std::cout << "Button " << role << " is pressed\n" << std::endl;
  }
  if (event.data.button.state == 0)
  {
    std::cout << "Button " << role << " is released\n" << std::endl;
  }

}

// ----------------------------------------------------------------------------
void vtkSMVRDebugStyleProxy::HandleValuator(const vtkVREvent& event)
{
  unsigned int xIdx = this->GetChannelIndexForValuatorRole("Mouse Position X");
  //cout << "Got a value for 'X' of " << event.data.valuator.channel[xIdx] << std::endl;
  this->MoveX = event.data.valuator.channel[xIdx];

  unsigned int yIdx = this->GetChannelIndexForValuatorRole("Mouse Position Y");
  //cout << "Got a value for 'Y' of " << event.data.valuator.channel[yIdx] << std::endl;
  this->MoveY = event.data.valuator.channel[yIdx];
}

// ----------------------------------------------------------------------------
void vtkSMVRDebugStyleProxy::HandleTracker(const vtkVREvent& event)
{
  std::string role = this->GetTrackerRole(event.name);

  if (role == "Tracker" && this->EnableReport)
  {
    // Best practice is to do the least amount of work here, saving any work for Update()
    this->TrackerMatrix->DeepCopy(event.data.tracker.matrix);
  }
}

// ----------------------------------------------------------------------------
bool vtkSMVRDebugStyleProxy::HandleEvent(const vtkVREvent& event)
{
  switch (event.eventType)
  {
    case BUTTON_EVENT:
      this->HandleButton(event);
      break;
    case VALUATOR_EVENT:
      this->HandleValuator(event);
      break;
    case TRACKER_EVENT:
      this->HandleTracker(event);
      break;
  }
  return false;
}
