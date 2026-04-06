const express = require("express");
const axios = require("axios");

const app = express();

const CLIENT_ID = "SPOTCLIENTID";
const CLIENT_SECRET = "SPOTCLIENTSEC";

const REDIRECT_URI = "http://127.0.0.1:3000/callback";

const ESP_IP = "ESPIP";

app.get("/login", (req, res) => {

    const scope = "user-read-playback-state user-modify-playback-state";

    res.redirect(
        "https://accounts.spotify.com/authorize" +
        "?client_id=" + CLIENT_ID +
        "&response_type=code" +
        "&redirect_uri=" + encodeURIComponent(REDIRECT_URI) +
        "&scope=" + encodeURIComponent(scope)
    );

});

app.get("/callback", async (req, res) => {

    const code = req.query.code;

    const response = await axios.post(
        "https://accounts.spotify.com/api/token",
        new URLSearchParams({
            grant_type: "authorization_code",
            code: code,
            redirect_uri: REDIRECT_URI,
            client_id: CLIENT_ID,
            client_secret: CLIENT_SECRET
        })
    );

    const access = response.data.access_token;
    const refresh = response.data.refresh_token;
    await axios.get(`http://${ESP_IP}:5000/store?access=${access}&refresh=${refresh}`);

    res.send("Spotify login complete");

});

app.listen(3000, "0.0.0.0", () => {
  console.log("Server running");
});
