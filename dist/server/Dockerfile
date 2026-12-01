# The netplay server as a Docker image (SERVER.txt, "In Docker"): the static netplay-server beside this file, in an
# image of nothing else. Built from the server's release, unpacked:
#
#     docker build -t netplay-server .
#     docker run -d --name netplay-server --restart unless-stopped -p 7845:7845/udp netplay-server
#     docker exec netplay-server netplay-server ctl players
#
# or with compose.yaml. It runs as nobody; its control socket (`ctl`) is in /run/netplay-server, which `docker exec`
# finds by RUNTIME_DIRECTORY, as the systemd service's. A password comes from MP_NETPLAY_SERVER_PASSWORD
# (docker run -e, or compose.yaml's environment), options after the image's name (--max-players 2).
FROM scratch
COPY --chmod=755 netplay-server /usr/local/bin/netplay-server
# The control socket's folder, made by copying LICENSE into it, as a FROM scratch image has no mkdir.
COPY --chown=65534:65534 --chmod=700 LICENSE /run/netplay-server/
USER 65534:65534
ENV RUNTIME_DIRECTORY=/run/netplay-server
EXPOSE 7845/udp
STOPSIGNAL SIGTERM
ENTRYPOINT ["/usr/local/bin/netplay-server"]
CMD ["--port", "7845"]
