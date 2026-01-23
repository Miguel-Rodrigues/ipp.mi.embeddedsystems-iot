// HTML Header Code
const String htmlPage_HEAD = R"=====(
<!DOCTYPE html>
<html>
<head>
<meta name='viewport' content='width=device-width, initial-scale=1.0'/>
<link rel=\"icon\" href=\"data:,\">
<meta http-equiv="refresh" content="5">
<title>ESP32 Web Server</title>
</head>
)=====";

// HTML Body Code
const String htmlPage_BODYStart = R"=====(
<body>
<h1>WEMOS D1 R32 ESP32</h1>
)=====";

const String htmlPage_BODYEnd = R"=====(
</body>
</html>
)=====";

// HTML NUMBER OF SAMPLES
const String html_num_conn = R"=====(
<br style="line-height:5px">
<div id='content’>
<div>
<blc>
<blc>Number of connections:
)=====";

// HTML Temperature reading
const String html_temp = R"=====(
<br style="line-height:5px">
<div id='content’>
<div>
<blc>
<blc>Temperature:
)=====";

const String html_end = R"=====(
</blc>
</blc>
</div>
</div>
<hr>
)=====";