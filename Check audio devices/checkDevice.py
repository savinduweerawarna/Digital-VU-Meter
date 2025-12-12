import soundcard as sc
print("Speakers:", sc.all_speakers())
print("Microphones:", sc.all_microphones(include_loopback=True))
