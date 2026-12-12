FROM python:3.13-slim
RUN pip install --no-cache-dir waitress==3.0.2 && useradd --system --create-home ctr && install -d -o ctr -g ctr /data
WORKDIR /app
COPY server.py .
USER ctr
ENV CTR_RUN_DB=/data/daily.sqlite3
CMD ["waitress-serve", "--listen=*:8787", "--max-request-body-size=256", "--call", "server:create_app"]
