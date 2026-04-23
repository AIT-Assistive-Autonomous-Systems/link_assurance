std_msgs/Header header
uint8 external_link_state
uint8 station_service_state
float32 rtt_ms_outbound
float32 rtt_ms_inbound
float32 jitter_ms_outbound
float32 jitter_ms_inbound
uint32 missed_probe_count
uint32 stale_reply_count
uint32 liveliness_loss_count
uint32 deadline_miss_count

uint8 CONNECTED=0
uint8 DEGRADED=1
uint8 LOST=2

uint8 NOT_CONFIGURED=0
uint8 OK=1
uint8 FAILED=2
