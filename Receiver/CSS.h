/* ----------- Headerfile for css defines for the webserver ----------
 * License: 2-Clause BSD License
 * Copyright (c) 2023-2027 codingABI
 */
#pragma once

// Base body css with inline background pattern (My first svg background pattern :-) )
// Strange raw string literal R"__CSS__"__CSS__ because of trouble with // (like https://arduino.stackexchange.com/questions/57251/arduino-ide-c-11-raw-string-literal-have-issues-with-in-http-complier-t)
const char CSS_BODY[]=R"__CSS__"__CSS__(
body {
background-color:#202020;
color:white;
margin:0;
padding:0;
font-family:'Helvetica Neue', 'Helvetica', 'Arial', sans-serif;
background-blend-mode: darken;
background-repeat: repeat, no-repeat;
background-image: url("data:image/svg+xml,%3Csvg xmlns=\"http://www.w3.org/2000/svg\" width='48' height='24'%3E%3Cpath stroke='none' fill='%23252525' d='M23,4l-8 -4l-8 4l16 8l16 -8l-8 -4z M7,12 l-8 4v8l16 -8z M39,12 l8 4l2 -1v8l-2 1-16 -8z'/%3E%3Cpath stroke='none' fill='%23171717' d='M15,0l8 4v-5h-8zM23,12v13h-6l-2 -1v-8l-8 -4v-8zM31 0l8 4v8l8 4l2 -1v-18h-18zM31 16v8l2 1h14v-1z'/%3E%3Cpath stroke='%23000000' stroke-width='1' stroke-linecap='round' stroke-linejoin='round' fill='none' d='M23,-1v5l-8 -4v-1m0 1l-8 4l16 8l16 -8l-8 -4v-1m0 1l-8 4m-16 0v8l8 4v8m-2 1l2 -1l2 1m-2 -9l-16 8v1m0 -1l-2 -1m2 -7v-16l-2 -1m2 1l2 -1m-4 16l2 1l8 -4m16 0v13m6 0l2 -1l2 1m-2 -1v-8l8 -4v-8m10 19l-2 1v1m0 -1l-16 -8m8 -4l8 4l2 -1l-2 1v-16l-2 -1m2 1l2 -1'/%3E%3C/svg%3E"),linear-gradient(to bottom,#0A0A0A 0%,#202020 90%,#ffffff);
})__CSS__"__CSS__";

// CSS link style
const char CSS_INPUT[]=R"__CSS__(
input[type=text],input[type=password] {
width: 100%;
padding: 12px 20px;
margin: 8px 0;
box-sizing: border-box;
border-radius: 6px;
background-color: black;
color: white;
}

input[type=text]:focus, input[type=password]:focus {
background-color: white;
color: black;
})__CSS__";

// CSS link style
const char CSS_A[]=R"__CSS__(
a:link, a:visited, a {
color: white;
})__CSS__";

// CSS button style
const char CSS_BUTTON[]=R"__CSS__(
.button {
vertical-align: middle;
background-color: black;
border: 2px solid gray;
border-radius: 12px;
color: white;
padding: 5px 32px;
text-align: center;
text-decoration: none;
display: inline-block;
font-size: 16px;
transition-duration: 0.4s;
width: 100%;
}

.button:hover {
background-color: #606060;
color: white;
}

.button:focus-visible {
border: 2px solid #ffffff;
}

.button:active {
background-color: white;
color: black;
transform: scale(0.9);
transition-duration: 0;
})__CSS__";

// CSS table style
const char CSS_TABLE[]=R"__CSS__(
table {
width: 20rem;
margin-left:auto;
margin-right:auto;
}

td:first-child, th:first-child {
text-align:left
}

td.left, th.left {
text-align: left;
}

td,th {
text-align:center;
vertical-align: top;
padding: 5px;
font-size:0.75em;
}

table, th, td{
border-width: 1px;
border-style: dotted;
border-collapse: collapse;
}

table, td {
border-color: gray;
}

th {
background-color:#606060;
border-color: black;
}

tbody tr:nth-child(even)  {
background-color:#000000;
}

tbody tr:nth-child(odd) {
background-color:#202020;
})__CSS__";
