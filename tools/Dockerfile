FROM python:3.11.4-bullseye

RUN mkdir /betweenness_py
WORKDIR /betweenness_py

COPY ./* ./

RUN apt-get update

RUN pip3 install -r requirements.txt


CMD python3 main.py generate-map-csv ${COORDS_LA} ${COORDS_LO} ${PERIMETER} ${OUT_DIR}
