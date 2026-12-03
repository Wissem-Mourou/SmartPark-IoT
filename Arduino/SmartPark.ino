long mesurerDistance(int trigPin, int echoPin){
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duree = pulseIn(echoPin, HIGH);
  long distance = duree * 0.034 / 2;
  return distance;
}

void setup(){

  Serial.begin(9600);

  pinMode(2, OUTPUT);
  pinMode(3, INPUT);

  pinMode(4, OUTPUT);
  pinMode(5, INPUT);

  // LEDs Place 1
  pinMode(6, OUTPUT); // Rouge
  pinMode(7, OUTPUT); // Verte

  // LEDs Place 2
  pinMode(8, OUTPUT); // Rouge
  pinMode(9, OUTPUT); // Verte
}

void loop(){

  long distance1 = mesurerDistance(2, 3);

  long distance2 = mesurerDistance(4, 5);
  
  // PLACE 1
  Serial.print("Place 1 : ");
  Serial.print(distance1);
  Serial.print(" cm - ");

  if (distance1 <= 20){
    Serial.println("OCCUPEE");
    digitalWrite(6, HIGH);
    digitalWrite(7, LOW);
  }
  else{
    Serial.println("LIBRE");
    digitalWrite(6, LOW);
    digitalWrite(7, HIGH);
  }
  // PLACE 2
  Serial.print("Place 2 : ");
  Serial.print(distance2);
  Serial.print(" cm - ");

  if (distance2 <= 20){
    Serial.println("OCCUPEE");
    digitalWrite(8, HIGH);
    digitalWrite(9, LOW);
  }
  else{

    Serial.println("LIBRE");
    digitalWrite(8, LOW);
    digitalWrite(9, HIGH);
  }
  Serial.println("--------------------");
  delay(500);
}