# Grafana Alloy scrape config

The device serves Prometheus metrics on `http://air-monitor.local/metrics`
(port 80). Give it a DHCP reservation, or make sure that mDNS names resolve
from the cluster, then add a scrape target to the Alloy configuration:

```text
prometheus.scrape "air_monitor" {
  targets = [{
    "__address__" = "air-monitor.lan:80",
    "instance"    = "air-monitor",
  }]
  scrape_interval = "30s"
  scrape_timeout  = "10s"
  forward_to      = [prometheus.remote_write.default.receiver]
}
```

Check the endpoint by hand with `task metrics` or:

```bash
curl -fsS http://air-monitor.local/metrics
```

Sensors that deliver no data leave their series out instead of reporting
zeros, so gaps in the graphs mean missing data. `airmon_sensor_up` tells
which sensor is at fault.

The alert rules are in [`alerts.yaml`](alerts.yaml) and the dashboard in
[`dashboard.json`](dashboard.json).
