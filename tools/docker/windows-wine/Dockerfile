# Wine, to run the Windows cross build (see ../windows-cross). x86_64 only.
#
#   docker build --platform linux/amd64 -t ddb-windows-wine tools/docker/windows-wine
#   docker run -d --init --platform linux/amd64 --name ddb-windows-wine ddb-windows-wine sleep infinity
#   docker exec ddb-windows-cross tar -C FOLDER -c . | docker exec -i ddb-windows-wine sh -c 'mkdir -p /app && tar -C /app -x'
FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive
ENV WINEDEBUG=-all

RUN apt-get -qq update && apt-get install -y -qq wine wine64 xvfb xauth

# the first run creates the wine folder
RUN xvfb-run -a wine cmd /c exit
