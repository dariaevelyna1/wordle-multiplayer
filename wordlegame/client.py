import socket
import threading
import queue
import time
import tkinter as tk
import webview
HOST = "192.168.64.3"
PORT = 5555

sock = None
window = None

my_name = ""
pending_name = ""
lobby = {}
last_guess = ""
playing = 0


def call_page(command):
    try:
        window.evaluate_js(command)
    except:
        pass

def show_status(text):
    call_page('showStatus("' + text + '")')

def show_join_error(text):
    call_page('showJoinError("' + text + '")')

def show_screen(text):
    call_page('showScreen("' + text + '")')

def add_message(text):
    call_page('addMessage("' + text + '")')

def show_lobby():
    text =""
    names = sorted(lobby)
    for i in range(len(names)):
        if i > 0:
            text += ","
        text = text + names[i] + ":" + str(lobby[names[i]])
    call_page('showLobby("' + text + '", "' + my_name + '")')


def send_line(text):
    try:
        sock.sendall((text + "\n").encode())
        print("sent:", text)
    except:
        print("SEND FAILED:", text)
        show_status("connection loss")


def handle_line(line):
    global my_name
    global last_guess
    global playing
    parts = line.split()
    if len(parts) == 0:
        return
    command = parts[0]
    if command == "WELCOME":
        show_status("connected to " + HOST)
    elif command == "OK":
        if my_name == "":
            my_name = pending_name
            show_screen("lobby")
            show_status("joined as " + my_name)

    elif command == "LOBBY":
        lobby.clear()
        for i in range(1, len(parts)):
            name = parts[i]
            if name[len(name) - 1] == "*":
                name = name[0:len(name) - 1]
                lobby[name] = 1
            else:
                lobby[name] = 0
        show_lobby()

    elif command == "JOINED":
        lobby[parts[1]] = 0
        show_lobby()

    elif command == "LEFT":
        if parts[1] in lobby:
            del lobby[parts[1]]
        show_lobby()

    elif command == "READYSTATE":
        lobby[parts[1]] = 1
        if parts[1] == my_name:
            call_page("setReadyDone()")
        show_lobby()

    elif command == "STARTING":
        show_status(parts[1] + " started the round")

    elif command == "PLAYERS":
        others = ""
        for i in range(1, len(parts)):
            if parts[i] != my_name:
                if others != "":
                    others = others + ","
                others = others + parts[i]
        call_page('setPlayers("' + others + '")')

    elif command == "START":
        playing = 1
        last_guess = ""
        show_screen("game")
        call_page("startRound()")
        show_status("type a word and press enter")

    elif command == "WAIT":
        playing = 0
        call_page("setWatching()")
        show_status("watching - you play from the next round")


    elif command == "RESULT":
        pattern = parts[1]
        row = int(parts[2]) - 1
        call_page('paintMyRow(' + str(row) + ', "' + last_guess + '", "' + pattern + '")')

    elif command == "PROGRESS":
        name = parts[1]
        row = int(parts[2]) - 1
        pattern = parts[3]
        call_page('paintOtherRow("' + name + '", ' + str(row) + ', "' + pattern + '")')

    elif command == "SOLVED":
        add_message(parts[1] + " solved it in " + parts[2] + " guesses (" + parts[3] + "s)")
        if parts[1] == my_name:
            playing = 0
            show_status("you solved it in " + parts[2] + " guesses")

    elif command == "FAILED":
        add_message(parts[1] + " ran out of guesses")
        if parts[1] == my_name:
            playing = 0
            show_status("out of guesses")

    elif command == "END":
        playing = 0
        call_page('startLeaderboard("' + parts[1] + '")')

    elif command == "RANK":
        call_page('addRank("' + parts[1] + '", "' + parts[2] + '", "' +
                  parts[3] + '", "' + parts[4] + '")')
    elif command == "ERR":
        reason = line[4:]
        if my_name == "":
            show_join_error(reason)
        else:
            show_status(reason)

    else:
        add_message(line)

class Api :
    def join(self, name):
        global pending_name
        print("join clicked, name =", name)

        name = name.strip()
        if name == "":
            show_join_error("you need to type a name first")
            return
        pending_name = name
        send_line("JOIN " + name)

    def ready(self):
        send_line("READY")

    def begin(self):
        send_line("BEGIN")

    def guess(self, word):
        global last_guess;
        if playing == 0:
            show_join_error("you cannot guess right now")
            return
        last_guess = word
        send_line("GUESS " + word)

    def quit(self):
        send_line("QUIT")


def network_loop():
    global sock
    print(time.strftime("%H:%M:%S"), "thread started")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    print(time.strftime("%H:%M:%S"), "about to connect to", HOST, PORT)
    try:
        sock.connect((HOST, PORT))
    except:
        print(time.strftime("%H:%M:%S"), "CANNOT CONNECT")
        show_status("cant connect")
        return
    print(time.strftime("%H:%M:%S"), "connected")
    print("connected, my local port is", sock.getsockname()[1])

    buffer = ""
    while True:
        print("waiting for data")
        try:
            data = sock.recv(4096)
        except Exception as e:
            print("RECV FAILED:", e)
            show_status("connection loss")
            return
        print("got", len(data), "bytes")
        if len(data) == 0:
            print("SERVER CLOSED THE CONNECTION")
            show_status("the server closed the connection")
            return
        buffer = buffer + data.decode()
        pieces = buffer.split("\n")
        buffer = pieces[len(pieces) - 1]
        for i in range(len(pieces) - 1):
            one = pieces[i].strip()
            print("from server:", one)
            try:
                handle_line(one)
            except Exception as e:
                print("handle_line CRASHED on", one, "-", e)

window = webview.create_window("Wordle", "index.html", js_api=Api(), width=900, height=760, background_color= "#121213")
webview.start(network_loop)













