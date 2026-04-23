# header.frame_id carries the probe sender node_id.
std_msgs/Header header
uint64 sequence_id
string initiator_id
string responder_id
uint8 direction
string challenge

uint8 DIRECTION_STATION_TO_AGENT=0
uint8 DIRECTION_AGENT_TO_STATION=1
