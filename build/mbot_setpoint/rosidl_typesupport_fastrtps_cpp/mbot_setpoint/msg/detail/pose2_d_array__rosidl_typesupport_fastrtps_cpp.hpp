// generated from rosidl_typesupport_fastrtps_cpp/resource/idl__rosidl_typesupport_fastrtps_cpp.hpp.em
// with input from mbot_setpoint:msg/Pose2DArray.idl
// generated code does not contain a copyright notice

#ifndef MBOT_SETPOINT__MSG__DETAIL__POSE2_D_ARRAY__ROSIDL_TYPESUPPORT_FASTRTPS_CPP_HPP_
#define MBOT_SETPOINT__MSG__DETAIL__POSE2_D_ARRAY__ROSIDL_TYPESUPPORT_FASTRTPS_CPP_HPP_

#include <cstddef>
#include "rosidl_runtime_c/message_type_support_struct.h"
#include "rosidl_typesupport_interface/macros.h"
#include "mbot_setpoint/msg/rosidl_typesupport_fastrtps_cpp__visibility_control.h"
#include "mbot_setpoint/msg/detail/pose2_d_array__struct.hpp"

#ifndef _WIN32
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wunused-parameter"
# ifdef __clang__
#  pragma clang diagnostic ignored "-Wdeprecated-register"
#  pragma clang diagnostic ignored "-Wreturn-type-c-linkage"
# endif
#endif
#ifndef _WIN32
# pragma GCC diagnostic pop
#endif

#include "fastcdr/Cdr.h"

namespace mbot_setpoint
{

namespace msg
{

namespace typesupport_fastrtps_cpp
{

bool
ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_mbot_setpoint
cdr_serialize(
  const mbot_setpoint::msg::Pose2DArray & ros_message,
  eprosima::fastcdr::Cdr & cdr);

bool
ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_mbot_setpoint
cdr_deserialize(
  eprosima::fastcdr::Cdr & cdr,
  mbot_setpoint::msg::Pose2DArray & ros_message);

size_t
ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_mbot_setpoint
get_serialized_size(
  const mbot_setpoint::msg::Pose2DArray & ros_message,
  size_t current_alignment);

size_t
ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_mbot_setpoint
max_serialized_size_Pose2DArray(
  bool & full_bounded,
  bool & is_plain,
  size_t current_alignment);

bool
ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_mbot_setpoint
cdr_serialize_key(
  const mbot_setpoint::msg::Pose2DArray & ros_message,
  eprosima::fastcdr::Cdr &);

size_t
ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_mbot_setpoint
get_serialized_size_key(
  const mbot_setpoint::msg::Pose2DArray & ros_message,
  size_t current_alignment);

size_t
ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_mbot_setpoint
max_serialized_size_key_Pose2DArray(
  bool & full_bounded,
  bool & is_plain,
  size_t current_alignment);

}  // namespace typesupport_fastrtps_cpp

}  // namespace msg

}  // namespace mbot_setpoint

#ifdef __cplusplus
extern "C"
{
#endif

ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_mbot_setpoint
const rosidl_message_type_support_t *
  ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_fastrtps_cpp, mbot_setpoint, msg, Pose2DArray)();

#ifdef __cplusplus
}
#endif

#endif  // MBOT_SETPOINT__MSG__DETAIL__POSE2_D_ARRAY__ROSIDL_TYPESUPPORT_FASTRTPS_CPP_HPP_
