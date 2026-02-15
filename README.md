# TCP Relay
A program that relays a single upstream tcp connection downstream to connected(_subscribed_) peers.

<p align="center">
  <img src="./assets/diagram0.png" width=60% />
</p>

# Usage
Build the program by running `make -j69`.

To run the program, you must provide the listening port for which downstream clients will connect
and the remote host and port for which to relay to connected peers like so:
```sh
# This'll relay tcp traffic from localhost:7070 to connected client peers on :6969
$ ./app 6969 localhost 7070
```


# License
See [LICENSE](./LICENSE).
