# ReMap short-link relay

Google Maps "Share" makes short links such as `https://maps.app.goo.gl/AbC123`. The link is only a
code: the place it points to is known only to Google's servers. ReMap reads every other map link on
the device, but it cannot read these.

This relay turns a short link into the full Google Maps link, which ReMap then reads offline. ReMap
only uses it when the user turns on **Settings → Privacy → Look up short links automatically**.

## What it does

`GET /resolve?url=https://maps.app.goo.gl/AbC123` returns `{"url": "https://www.google.com/maps/place/..."}`.

- It makes one request to Google per short link (at most three when an old `goo.gl/maps` link
  goes through `maps.app.goo.gl`). It reads only the redirect address and never loads a page.
- It sends no cookies and no data about the user. Google sees the relay's address, not the user's.
- It accepts only `maps.app.goo.gl` and `goo.gl/maps` links and returns only Google Maps links, so it
  cannot be used to fetch other sites.
- It keeps nothing: no request logs, no stored links. The rate limit holds addresses in memory for
  one minute only.

Errors: `400` not a Google Maps short link, `429` too many requests (30 a minute per address),
`502` Google did not redirect to a map, `504` Google did not answer. The app then shows its
"open in browser" message instead.

`GET /health` returns `{"ok": true}`.

## Option 1: Cloudflare Workers (free, no domain needed)

1. Make a free account at https://dash.cloudflare.com/sign-up.
2. Go to **Workers & Pages** and select **Create application**.
3. Choose **Start with Hello World!**. Name the Worker `remap-relay` and select **Deploy**.
4. Select **Edit code**. The editor shows one file, `worker.js`, with the Hello World code.
   Delete all of it, paste the whole of [`src/resolve.js`](src/resolve.js) in its place
   (the relay is that one file), and select **Deploy**.
5. Open `https://remap-relay.<your-subdomain>.workers.dev/health`. It should show `{"ok":true}`.
   The exact address is on the Worker's page, under **Domains & Routes**.
6. In the Worker's **Settings → Observability**, turn **Workers Logs** off if it is on.

To update the relay later, repeat step 4 with the new `src/resolve.js`.

Deploying from GitHub instead: choose **Import a repository** in step 3, pick this repository,
and set the root directory to `relay`. Cloudflare then reads `wrangler.toml` and deploys on every
push. From a computer with Node, `npx wrangler login` and `npx wrangler deploy` in this folder do the
same once.

The free plan allows 100,000 requests a day. Before a public release, add a custom domain under
**Settings → Domains & Routes** so the address can move later without an app update.

## Option 2: a VPS (Oracle Cloud Always Free or any other)

Android only talks to the relay over HTTPS, so the server needs a certificate. Point a domain or a
free subdomain (DuckDNS, deSEC) at the server, then:

```sh
docker build -t remap-relay .
docker run -d --restart unless-stopped --name remap-relay -p 127.0.0.1:8080:8080 \
  -e TRUST_PROXY=1 remap-relay
```

and run Caddy with `Caddyfile.example` (your domain filled in) for HTTPS. Open ports 80 and 443 in
the server's firewall and, on Oracle, in the subnet's security list.

Without Docker: Node 20 or newer, `TRUST_PROXY=1 node src/server.js`.

## Point the app at it

Put the address in `android/app/src/main/res/values/donottranslate.xml`, string
`short_link_relay_url`, for example `https://remap-relay.example.workers.dev`. Users can also set
their own relay under **Settings → Privacy → Short-link relay address**.

## Tests

`npm test` (Node 20+). The tests stand in for Google, so they need no network.
