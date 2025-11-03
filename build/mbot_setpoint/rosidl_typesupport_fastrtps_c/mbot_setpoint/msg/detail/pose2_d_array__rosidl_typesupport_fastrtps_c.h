// generated from rosidl_typesupport_fastrtps_c/resource/idl__rosidl_typesupport_fastrtps_c.h.em
// with input from mbot_setpoint:msg/Pose2DArray.idl
// generated code does not contain a copyright notice
#ifndef MBOT_SETPOINT__MSG__DETAIL__POSE2_D_ARRAY__ROSIDL_TYPESUPPORT_FASTRTPS_C_H_
#define MBOT_SETPOINT__MSG__DETAIL__POSE2_D_ARRAY__ROSIDL_TYPESUPPORT_FASTRTPS_C_H_


#include <stddef.h>
#include "rosidl_runtime_c/message_type_support_struct.h"
#include "rosidl_typesupport_interface/macros.h"
#include "mbot_setpoint/msg/rosidl_typesupport_fastrtps_c__visibility_control.h"
#include "mbot_setpoint/msg/detail/pose2_d_array__struct.h"
#include "fastcdr/Cdr.h"

#ifdef __cplusplus
extern "C"
{
#endif

ROSIDL_TYPESUPPORT_FASTRTPS_C_PUBLIC_mbot_setpoint
bool cdr_serialize_mbot_setpoint__msg__Pose2DArray(
  const mbot_setpoint__msg__Pose2DArray * ros_message,
  eprosima::fastcdr::Cdr & cdr);

ROSIDL_TYPESUPPORT_FASTRTPS_C_PUBLIC_mbot_setpoint
bool cdr_deserialize_mbot_setpoint__msg__Pose2DArray(
  eprosima::fastcdr::Cdr &,
  mbot_setpoint__msg__Pose2DArray * ros_message);

ROSIDL_TYPESUPPORT_FASTRTPS_C_PUBLIC_mbot_setpoint
size_t get_serialized_size_mbot_setpoint__msg__Pose2DArray(
  const void * untyped_ros_message,
  size_t current_alignment);

ROSIDL_TYPESUPPORT_FASTRTPS_C_PUBLIC_mbot_setpoint
size_t max_serialized_size_mbot_setpoint__msg__Pose2DArray(
  bool & full_bounded,
  bool & is_plain,
  size_t current_alignment);

ROSIDL_TYPESUPPORT_FASTRTPS_C_PUBLIC_mbot_setpoint
bool cdr_serialize_key_mbot_setpoint__msg__Pose2DArray(
  const mbot_setpoint__msg__Pose2DArray * ros_message,
  eprosima::fastcdr::Cdr & cdr);

ROSIDL_TYPESUPPORT_FASTRTPS_C_PUBLIC_mbot_setpoint
size_t get_serialized_size_key_mbot_setpoint__msg__Pose2DArray(
  const void * untyped_ros_message,
  size_t current_alignment);

ROSIDL_TYPESUPPORT_FASTRTPS_C_PUBLIC_mbot_setpoint
size_t max_serialized_size_key_mbot_setpoint__msg__Pose2DArray(
  bool & full_bounded,
  bool & is_plain,
  size_t current_alignment);

ROSIDL_TYPESUPPORT_FASTRTPS_C_PUBLIC_mbot_setpoint
const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_fastrtps_c, mbot_setpoint, msg, Pose2DArray)();

#ifdef __cplusplus
}
#endif

#endif  // MBOT_SETPOINT__MSG__DETAIL__POSE2_D_ARRAY__ROSIDL_TYPESUPPORT_FASTRTPS_C_H_
